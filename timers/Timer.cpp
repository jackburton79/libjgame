/*
 * Timer.cpp
 *
 *  Created on: 11/ago/2012
 *      Author: stefano
 */


#include <jgame/Timer.h>


#include <cstdint>

#include <SDL.h>

namespace jgame {


Timer::timer_map Timer::sNamedTimers;

// The timers with a callback, by the number their maker got. SDL's thread only
// posts that number, and Events::Pump() looks for it here: so a timer that was
// removed doesn't run, even if its event was already on its way.
struct CallbackTimer {
	SDL_TimerID sdlTimer;
	timer_function function;
	void* parameter;
	bool periodic;
};

static std::map<int, CallbackTimer> sCallbackTimers;
static int sLastId = 0;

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


// Called by Events::Pump(), through the event
static void
RunTimer(void* id)
{
	auto i = sCallbackTimers.find((int)reinterpret_cast<intptr_t>(id));
	if (i == sCallbackTimers.end())
		return;
	// The function may add and remove timers, this one too
	const CallbackTimer timer = i->second;
	if (!timer.periodic)
		sCallbackTimers.erase(i);
	timer.function(timer.parameter);
}


/* static */
void
Timer::_PostEvent(void* id)
{
	SDL_Event event;
	SDL_zero(event);
	event.type = _EventType();
	event.user.code = kTimerEventCode;
	event.user.data1 = reinterpret_cast<void*>(&RunTimer);
	event.user.data2 = id;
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

	for (const auto& timer : sCallbackTimers)
		SDL_RemoveTimer(timer.second.sdlTimer);
	sCallbackTimers.clear();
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
Timer::_OneShotCallback(uint32, void* id)
{
	_PostEvent(id);
	return 0;
}


/* static */
uint32
Timer::_PeriodicCallback(uint32 interval, void* id)
{
	_PostEvent(id);
	return interval;
}


/* static */
int
Timer::_AddTimer(uint32 time, timer_function func, void* parameter, bool periodic)
{
	_EventType();
	const int id = ++sLastId;
	SDL_TimerID sdlTimer = SDL_AddTimer(time,
		periodic ? _PeriodicCallback : _OneShotCallback,
		reinterpret_cast<void*>((intptr_t)id));
	if (sdlTimer == 0)
		return 0;
	sCallbackTimers[id] = { sdlTimer, func, parameter, periodic };
	return id;
}


/* static */
int
Timer::AddOneShotTimer(uint32 time, timer_function func, void* parameter)
{
	return _AddTimer(time, func, parameter, false);
}


/* static */
int
Timer::AddPeriodicTimer(uint32 interval, timer_function func, void* parameter)
{
	return _AddTimer(interval, func, parameter, true);
}


/* static */
void
Timer::RemoveTimer(int id)
{
	auto i = sCallbackTimers.find(id);
	if (i == sCallbackTimers.end())
		return;
	SDL_RemoveTimer(i->second.sdlTimer);
	sCallbackTimers.erase(i);
}


/* static */
void
Timer::RemovePeriodicTimer(int id)
{
	RemoveTimer(id);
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


} // namespace jgame
