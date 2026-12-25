#include <jgame/Events.h>
#include <jgame/Keyboard.h>
#include <jgame/Timer.h>

#include "../support/SDLCompat.h"

#include <SDL.h>

#include <cstdio>
#include <cstdlib>

using namespace jgame;

static int sFailures = 0;
static int sTimerCalls = 0;

#define CHECK(cond, msg) \
	do { \
		if (!(cond)) { \
			std::printf("FAIL: %s\n", msg); \
			sFailures++; \
		} \
	} while (0)

static void
OnTimer(void* parameter)
{
	sTimerCalls += *static_cast<int*>(parameter);
}

static void
PushKey(SDL_Scancode scancode, Uint8 repeat)
{
	SDL_Event event;
	SDL_zero(event);
	event.type = SDL_KEYDOWN;
	event.key.keysym.scancode = scancode;
	event.key.repeat = repeat;
	SDL_PushEvent(&event);
}

int
main()
{
	if (SDL_Init(SDL_INIT_EVENTS) != 0) {
		std::printf("SDL_Init: %s\n", SDL_GetError());
		return EXIT_FAILURE;
	}

	CHECK(!Keyboard::WasKeyPressed(Keyboard::KEY_SPACE), "nothing pressed yet");

	PushKey(SDL_SCANCODE_SPACE, 0);
	PushKey(SDL_SCANCODE_W, 1);		// auto-repeat: ignored
	Events::Pump();
	CHECK(Keyboard::WasKeyPressed(Keyboard::KEY_SPACE), "space went down");
	CHECK(!Keyboard::WasKeyPressed(Keyboard::KEY_W), "auto-repeat is not a press");
	CHECK(Keyboard::WasKeyPressed(Keyboard::KEY_W, true)
		&& Keyboard::WasKeyPressed(Keyboard::KEY_SPACE, true), "auto-repeat when asked for");

	// The text typed, all of it. (sdl2-compat crashes if a program pushes it)
	if (IsSDL2Compat())
		std::printf("SKIP: this SDL can't carry the text typed\n");
	else {
		SDL_Event text;
		SDL_zero(text);
		text.type = SDL_TEXTINPUT;
		SDL_strlcpy(text.text.text, "per", sizeof(text.text.text));
		SDL_PushEvent(&text);
		SDL_strlcpy(text.text.text, "\xC3\xB2", sizeof(text.text.text));
		SDL_PushEvent(&text);
		Events::Pump();
		CHECK(Keyboard::TypedText() == "per\xC3\xB2", "the text typed");
		Events::Pump();
		CHECK(Keyboard::TypedText().empty(), "the text is reported once");
	}

	// The edge lasts one pump only
	Events::Pump();
	CHECK(!Keyboard::WasKeyPressed(Keyboard::KEY_SPACE), "press is reported once");

	// Timer callbacks run from Pump()
	int amount = 3;
	CHECK(Timer::Initialize(), "Timer::Initialize()");
	CHECK(Timer::AddOneShotTimer(1, OnTimer, &amount) != 0, "no timer id");
	for (int i = 0; i < 200 && sTimerCalls == 0; i++) {
		Timer::Wait(5);
		Events::Pump();
	}
	CHECK(sTimerCalls == 3, "timer callback ran");

	// Pump() can wait: for nothing, or until something happens
	Events::Pump();
	uint32 start = Timer::Ticks();
	Events::Pump(50);
	CHECK(Timer::Ticks() - start >= 45, "Pump() didn't wait");
	Timer::AddOneShotTimer(20, OnTimer, &amount);
	start = Timer::Ticks();
	Events::Pump(5000);
	CHECK(sTimerCalls == 6 && Timer::Ticks() - start < 4000, "an event didn't end the wait");
	PushKey(SDL_SCANCODE_SPACE, 0);
	Events::Pump(5000);
	CHECK(Keyboard::WasKeyPressed(Keyboard::KEY_SPACE), "the wait lost an event");
	Timer::TearDown();

	// A user event of the game's own is not taken for a timer's
	SDL_Event user;
	SDL_zero(user);
	user.type = SDL_USEREVENT;
	user.user.data1 = reinterpret_cast<void*>(&OnTimer);
	user.user.data2 = &amount;
	SDL_PushEvent(&user);
	Events::Pump();
	CHECK(sTimerCalls == 6, "a foreign user event was run");

	// A phone's app going to the background and back
	const auto pushApp = [](Uint32 type) {
		SDL_Event app;
		SDL_zero(app);
		app.type = type;
		SDL_PushEvent(&app);
	};
	CHECK(!Events::IsInBackground() && !Events::WentToBackground(), "in the foreground");
	pushApp(SDL_APP_WILLENTERBACKGROUND);
	pushApp(SDL_APP_DIDENTERBACKGROUND);
	Events::Pump();
	CHECK(Events::IsInBackground(), "in the background");
	CHECK(Events::WentToBackground(), "went to the background");
	CHECK(!Events::CameToForeground(), "not back yet");
	Events::Pump();
	CHECK(Events::IsInBackground() && !Events::WentToBackground(), "going there lasts one pump");
	pushApp(SDL_APP_WILLENTERFOREGROUND);
	pushApp(SDL_APP_DIDENTERFOREGROUND);
	Events::Pump();
	CHECK(!Events::IsInBackground() && Events::CameToForeground(), "back");
	Events::Pump();
	CHECK(!Events::CameToForeground(), "coming back lasts one pump");

	// The Back key of a phone is Escape. (sdl2-compat, which is what "SDL2" is on a Mac with Homebrew,
	// has no scancode for it: the event comes out as an unknown key, so there is nothing to check there)
	SDL_Event back;
	SDL_zero(back);
	back.type = SDL_KEYDOWN;
	back.key.state = SDL_PRESSED;
	back.key.keysym.scancode = SDL_SCANCODE_AC_BACK;
	SDL_PushEvent(&back);
	SDL_Event carried;
	if (SDL_PeepEvents(&carried, 1, SDL_PEEKEVENT, SDL_KEYDOWN, SDL_KEYDOWN) == 1
		&& carried.key.keysym.scancode == SDL_SCANCODE_AC_BACK) {
		Events::Pump();
		CHECK(Keyboard::WasKeyPressed(Keyboard::KEY_ESCAPE), "Back presses Escape");
	} else {
		std::printf("SKIP: this SDL can't carry the Back key\n");
		Events::Pump();
	}

	CHECK(!Events::QuitRequested(), "no quit yet");
	pushApp(SDL_APP_TERMINATING);
	Events::Pump();
	CHECK(Events::QuitRequested(), "the system ending the program is a quit");
	Events::RequestQuit();
	SDL_Event quit;
	SDL_zero(quit);
	quit.type = SDL_QUIT;
	SDL_PushEvent(&quit);
	Events::Pump();
	CHECK(Events::QuitRequested(), "quit requested");

	SDL_Quit();
	if (sFailures == 0)
		std::printf("EventsTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
