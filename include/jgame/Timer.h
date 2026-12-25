/*
 * Timer.h
 *
 *  Created on: 11/ago/2012
 *      Author: stefano
 *
 * Clock, named timers and callbacks. Times are in milliseconds.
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
	// Starts a timer, replacing the one with the same name if there is one
	static Timer* Set(const char* name, uint32 delay);
	// Null if it doesn't exist
	static Timer* Get(const char* name);

	bool Expired();
	// Restarts it with the same delay
	void Rearm();

	static void Wait(uint32 delay);
	// Waits until `maxDelay` after `start`, for a steady frame rate:
	// `start` is what Ticks() returned at the beginning of the frame
	static void WaitSync(uint32 start, uint32 maxDelay);
	// Call `func` once, or every `interval`. Events::Pump() runs the callbacks.
	// They return an id, or 0 if they fail.
	static int AddOneShotTimer(uint32 time, timer_function func, void* parameter);
	static int AddPeriodicTimer(uint32 interval, timer_function func, void* parameter);
	// Its function won't be called any more. Does nothing if the timer has ended.
	static void RemoveTimer(int id);
	[[deprecated("use RemoveTimer()")]]
	static void RemovePeriodicTimer(int id);

	// The time since SDL was started
	static uint32 Ticks();

private:
	friend class Events;

	Timer(uint32 delay);

	// The SDL event the callbacks are posted with, for Events::Pump() to run
	static uint32 _EventType();
	static bool _IsTimerEvent(uint32 type, int32 code);
	static void _PostEvent(void* id);
	static uint32 _OneShotCallback(uint32 interval, void* id);
	static uint32 _PeriodicCallback(uint32 interval, void* id);
	static int _AddTimer(uint32 time, timer_function func, void* parameter,
		bool periodic);

	uint32 fDelay;
	uint32 fExpirationTime;

	typedef std::map<std::string, Timer*> timer_map;
	static timer_map sNamedTimers;
};

} // namespace jgame
