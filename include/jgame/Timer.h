/*
 * Timer.h
 *
 *  Created on: 11/ago/2012
 *      Author: stefano
 *
 * Time, in milliseconds, in three ways:
 *
 * - Ticks(), Wait() and WaitSync(), the clock and the way to keep the pace;
 * - named timers: Set() one, and ask it now and then whether it Expired();
 * - callbacks: AddOneShotTimer() and AddPeriodicTimer(). They are run by
 *   Events::Pump(), so on the game's own thread, and only if it is called.
 */

#pragma once

#include <jgame/SupportDefs.h>

#include <map>
#include <string>

namespace jgame {


typedef void (*timer_function)(void* parameter);


class Timer {
public:
	static bool Initialize();
	static void TearDown();
	// A timer that expires after `delay`. It takes the place of the one with the
	// same name, which is deleted. TearDown() deletes them all.
	static Timer* Set(const char* name, uint32 delay);
	// Null if there is none by that name
	static Timer* Get(const char* name);

	bool Expired();
	// Starts again from now, with the same delay
	void Rearm();

	static void Wait(uint32 delay);
	// Waits until `maxDelay` after `start` (a time from Ticks()); not at all if it
	// is past already
	static void WaitSync(uint32 start, uint32 maxDelay);
	// `func` is called with `parameter`, once or every `interval`. They return the
	// number of the timer, 0 if it can't be made.
	static int AddOneShotTimer(uint32 time, timer_function func, void* parameter);
	static int AddPeriodicTimer(uint32 interval, timer_function func, void* parameter);
	static void RemovePeriodicTimer(int id);

	// Since SDL was started
	static uint32 Ticks();

	class Functor {
	public:
		Functor(timer_function func, void* parameter);
		timer_function& Function();
		void* Parameter();

	private:
		timer_function fFunction;
		void* fParameter;
	};

private:
	friend class Events;

	Timer(uint32 delay);

	// The SDL event the callbacks are posted with, for Events::Pump() to run
	static uint32 _EventType();
	static bool _IsTimerEvent(uint32 type, int32 code);
	static void _PostEvent(Functor* functor);
	static uint32 _OneShotCallback(uint32 interval, void* functor);
	static uint32 _PeriodicCallback(uint32 interval, void* functor);

	uint32 fDelay;
	uint32 fExpirationTime;

	typedef std::map<std::string, Timer*> timer_map;
	static timer_map sNamedTimers;
};

} // namespace jgame
