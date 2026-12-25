// Timer's one-shot and periodic callbacks: every one-shot runs once, even with
// no delay at all, a removed timer never runs again, removing one that isn't
// there is harmless, and nothing fires after TearDown().
#include <jgame/Events.h>
#include <jgame/Timer.h>

#include <SDL.h>

#include <cstdio>
#include <cstdlib>

using namespace jgame;

static int sFailures = 0;
static int sOneShotCalls = 0;
static int sPeriodicCalls = 0;

#define CHECK(cond, msg) \
	do { \
		if (!(cond)) { \
			std::printf("FAIL: %s\n", msg); \
			sFailures++; \
		} \
	} while (0)

static void
OnOneShot(void*)
{
	sOneShotCalls++;
}

static void
OnPeriodic(void*)
{
	sPeriodicCalls++;
}

static int sSelfRemoving = 0;
static int sSelfRemovingCalls = 0;

static void
OnSelfRemoving(void*)
{
	sSelfRemovingCalls++;
	Timer::RemoveTimer(sSelfRemoving);
}

// Pumps until `counter` reaches `wanted`, for at most `timeout` ms
static void
PumpUntil(const int& counter, int wanted, uint32 timeout)
{
	const uint32 start = Timer::Ticks();
	while (counter < wanted && Timer::Ticks() - start < timeout) {
		Events::Pump();
		Timer::Wait(1);
	}
}

int
main()
{
	if (SDL_Init(SDL_INIT_EVENTS) != 0 || !Timer::Initialize()) {
		std::printf("SDL_Init: %s\n", SDL_GetError());
		return EXIT_FAILURE;
	}

	// No delay: they can fire before AddOneShotTimer() has returned
	const int kOneShots = 200;
	for (int i = 0; i < kOneShots; i++)
		CHECK(Timer::AddOneShotTimer(i % 2, OnOneShot, nullptr) != 0, "no timer id");
	PumpUntil(sOneShotCalls, kOneShots, 2000);
	Events::Pump();
	CHECK(sOneShotCalls == kOneShots, "a one-shot timer didn't run, or ran twice");

	// Nothing to remove: must not touch anything
	Timer::RemoveTimer(123456);

	const int id = Timer::AddPeriodicTimer(5, OnPeriodic, nullptr);
	PumpUntil(sPeriodicCalls, 3, 2000);
	CHECK(sPeriodicCalls >= 3, "the periodic timer didn't run");
	Timer::RemoveTimer(id);
	Timer::RemoveTimer(id);

	// Removed: before it expires, and after, with its event still to be pumped
	const int oneShots = sOneShotCalls;
	const int early = Timer::AddOneShotTimer(5, OnOneShot, nullptr);
	Timer::RemoveTimer(early);
	const int late = Timer::AddOneShotTimer(1, OnOneShot, nullptr);
	const int latePeriodic = Timer::AddPeriodicTimer(1, OnPeriodic, nullptr);
	Events::Pump();
	const int periodic = sPeriodicCalls;
	Timer::Wait(30);
	Timer::RemoveTimer(late);
	Timer::RemoveTimer(latePeriodic);
	Events::Pump();
	CHECK(sOneShotCalls == oneShots, "a removed one-shot timer ran");
	CHECK(sPeriodicCalls == periodic, "a removed periodic timer ran");

	// A function can remove its own timer
	sSelfRemoving = Timer::AddPeriodicTimer(1, OnSelfRemoving, nullptr);
	PumpUntil(sSelfRemovingCalls, 1, 2000);
	Timer::Wait(20);
	Events::Pump();
	CHECK(sSelfRemovingCalls == 1, "a timer went on after removing itself");

	// Torn down with timers still pending: none may fire afterwards
	Timer::AddPeriodicTimer(5, OnPeriodic, nullptr);
	for (int i = 0; i < 50; i++)
		Timer::AddOneShotTimer(20, OnOneShot, nullptr);
	Timer::TearDown();
	const int oneShotsBefore = sOneShotCalls;
	const int periodicBefore = sPeriodicCalls;
	Timer::Wait(60);
	Events::Pump();
	CHECK(sOneShotCalls == oneShotsBefore, "a one-shot timer fired after TearDown()");
	CHECK(sPeriodicCalls == periodicBefore, "a periodic timer fired after TearDown()");

	SDL_Quit();

	if (sFailures == 0)
		std::printf("TimerTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
