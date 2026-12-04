/*
 * Timer.h
 *
 *  Created on: 11/ago/2012
 *      Author: stefano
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
	static Timer* Set(const char* name, uint32 delay);
	static Timer* Get(const char* name);

	bool Expired();
	void Rearm();

	static void Wait(uint32 delay);
	static void WaitSync(uint32 start, uint32 maxDelay);
	static int AddOneShotTimer(uint32 time, timer_function func, void* parameter);
	static int AddPeriodicTimer(uint32 interval, timer_function func, void* parameter);
	static void RemovePeriodicTimer(int id);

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
