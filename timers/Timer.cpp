/*
 * Timer.cpp
 *
 *  Created on: 11/ago/2012
 *      Author: stefano
 */


#include <jgame/Timer.h>


#include <iostream>
#include <mutex>
#include <sys/time.h>

#include <SDL.h>

namespace jgame {


Timer::timer_map Timer::sNamedTimers;

// The callbacks run on SDL's timer thread: everything that touches the maps,
// or a Functor in them, holds this lock. A Functor is freed by whoever takes it
// out of its map, so it is freed once.
static std::map<SDL_TimerID, Timer::Functor*> sPeriodicTimers;
static std::map<SDL_TimerID, Timer::Functor*> sOneShotTimers;
static std::mutex sTimersLock;

// What tells the timers' events from other SDL user events ('JGTM')
static const Sint32 kTimerEventCode = 0x4a47544d;


/* static */
uint32
Timer::_EventType()
{
	static const uint32 type = SDL_RegisterEvents(1);
	return type;
}


/* static */
bool
Timer::_IsTimerEvent(uint32 type, int32 code)
{
	return type == _EventType() && code == kTimerEventCode;
}


void
Timer::_PostEvent(Functor* functor)
{
	SDL_Event event;
	SDL_zero(event);
	event.type = _EventType();
	event.user.type = event.type;
	event.user.code = kTimerEventCode;
	event.user.data1 = reinterpret_cast<void*>(functor->Function());
	event.user.data2 = functor->Parameter();
	SDL_PushEvent(&event);
}

Timer::Timer(uint32 delay)
	:
	fDelay(delay),
	fExpirationTime(Ticks() + delay)
{
}


/* static */
bool
Timer::Initialize()
{
	if (SDL_InitSubSystem(SDL_INIT_TIMER) != 0)
		return false;
	return true;
}


/* static */
void
Timer::TearDown()
{
	for (auto timer : sNamedTimers) {
		delete timer.second;
	}
	sNamedTimers.clear();

	std::lock_guard<std::mutex> lock(sTimersLock);
	for (auto [id, functor] : sPeriodicTimers) {
		// Or it would go on firing with a deleted Functor
		SDL_RemoveTimer(id);
		delete functor;
	}
	sPeriodicTimers.clear();

	for (auto [id, functor] : sOneShotTimers) {
		// Cancel first: without this, a timer whose delay is about to
		// elapse could still fire (SDL timers run on their own thread)
		// and call back into a Functor we're about to delete.
		SDL_RemoveTimer(id);
		delete functor;
	}
	sOneShotTimers.clear();
}


/* static */
Timer*
Timer::Set(const char* name, uint32 delay)
{
	auto existing = sNamedTimers.find(name);
	if (existing != sNamedTimers.end())
		delete existing->second;

	sNamedTimers[name] = new Timer(delay);
	return sNamedTimers[name];
}


/*static */
Timer*
Timer::Get(const char* name)
{
	auto i = sNamedTimers.find(name);
	if (i == sNamedTimers.end())
		return NULL;
	return i->second;
}


bool
Timer::Expired()
{
	return Ticks() >= fExpirationTime;
}


void
Timer::Rearm()
{
	fExpirationTime = Ticks() + fDelay;
}


/* static */
uint32
Timer::_OneShotCallback(uint32 interval, void* castToFunctor)
{
	Functor* functor = reinterpret_cast<Functor*>(castToFunctor);

	std::lock_guard<std::mutex> lock(sTimersLock);
	// Not in the map: TearDown() cancelled it (and freed it) while this was
	// already on its way
	auto i = sOneShotTimers.begin();
	while (i != sOneShotTimers.end() && i->second != functor)
		i++;
	if (i == sOneShotTimers.end())
		return 0;
	sOneShotTimers.erase(i);

	_PostEvent(functor);
	delete functor;

	return 0;
}


/* static */
uint32
Timer::_PeriodicCallback(uint32 interval, void* castToFunctor)
{
	Functor* functor = reinterpret_cast<Functor*>(castToFunctor);

	std::lock_guard<std::mutex> lock(sTimersLock);
	// Not in the map: removed while this was already on its way
	auto i = sPeriodicTimers.begin();
	while (i != sPeriodicTimers.end() && i->second != functor)
		i++;
	if (i == sPeriodicTimers.end())
		return 0;

	_PostEvent(functor);

	return interval;
}


/* static */
int
Timer::AddOneShotTimer(uint32 delay, timer_function func, void* parameter)
{
	_EventType();
	Functor* functor = new Functor(func, parameter);
	// Held until the timer is in the map, or a short one could fire first,
	// not find itself, and never run
	std::lock_guard<std::mutex> lock(sTimersLock);
	SDL_TimerID id = SDL_AddTimer(delay, _OneShotCallback,
								reinterpret_cast<void*>(functor));
	if (id == 0) {
		delete functor;
		return 0;
	}
	sOneShotTimers[id] = functor;
	return id;
}


/* static */
int
Timer::AddPeriodicTimer(uint32 interval, timer_function func, void* parameter)
{
	_EventType();
	Functor* functor = new Functor(func, parameter);
	std::lock_guard<std::mutex> lock(sTimersLock);
	SDL_TimerID id = SDL_AddTimer(interval, _PeriodicCallback,
								reinterpret_cast<void*>(functor));
	if (id == 0) {
		delete functor;
		return 0;
	}
	sPeriodicTimers[id] = functor;
	return id;
}


void
Timer::RemovePeriodicTimer(int id)
{
	std::lock_guard<std::mutex> lock(sTimersLock);
	auto t = sPeriodicTimers.find(id);
	if (t == sPeriodicTimers.end())
		return;
	SDL_RemoveTimer(id);
	delete t->second;
	sPeriodicTimers.erase(t);
}


/* static */
uint32
Timer::Ticks()
{
	return SDL_GetTicks();
}


/* static */
void
Timer::Wait(uint32 delay)
{
	SDL_Delay(delay);
}


/* static */
void
Timer::WaitSync(uint32 start, uint32 maxDelay)
{
	int32 diff = (start + maxDelay) - Ticks();
	if (diff > 0)
		Wait(diff);
#if 0
	else
		std::cerr << Log::Yellow << "WaitSync: TOO SLOW!" << std::endl;
	std::cerr << Log::Normal;
#endif
}


// Functor
Timer::Functor::Functor(timer_function func, void* parameter)
	:
	fFunction(func),
	fParameter(parameter)
{
}


timer_function&
Timer::Functor::Function()
{
	return fFunction;
}


void*
Timer::Functor::Parameter()
{
	return fParameter;
}

} // namespace jgame
