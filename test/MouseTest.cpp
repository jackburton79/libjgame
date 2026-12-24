// The mouse: every click is there with its place, in the pixels of the screen
#include <jgame/Events.h>
#include <jgame/GraphicsEngine.h>
#include <jgame/Mouse.h>

#include <SDL.h>

#include <cstdio>
#include <cstdlib>

using namespace jgame;

static int sFailures = 0;

#define CHECK(cond, msg) \
	do { \
		if (!(cond)) { \
			std::printf("FAIL: %s\n", msg); \
			sFailures++; \
		} \
	} while (0)


static void
Push(uint32 type, int x, int y, uint8 button = 0)
{
	SDL_Event event;
	SDL_zero(event);
	event.type = type;
	const uint32 window = SDL_GetWindowID(GraphicsEngine::Get()->Window());
	if (type == SDL_MOUSEMOTION) {
		event.motion.windowID = window;
		event.motion.x = x;
		event.motion.y = y;
	} else {
		event.button.windowID = window;
		event.button.button = button;
		event.button.x = x;
		event.button.y = y;
	}
	SDL_PushEvent(&event);
}


static void
PushWindow(uint8 what)
{
	SDL_Event event;
	SDL_zero(event);
	event.type = SDL_WINDOWEVENT;
	event.window.event = what;
	SDL_PushEvent(&event);
}


int
main()
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	if (!GraphicsEngine::Initialize("test", 320, 240, 3)) {
		std::printf("FAIL: cannot initialize the graphics engine\n");
		return EXIT_FAILURE;
	}
	Events::Pump();

	// Two clicks and a movement in one go; the window is three times the screen
	Push(SDL_MOUSEBUTTONDOWN, 30, 60, SDL_BUTTON_LEFT);
	Push(SDL_MOUSEBUTTONUP, 33, 60, SDL_BUTTON_LEFT);
	Push(SDL_MOUSEBUTTONDOWN, 300, 90, SDL_BUTTON_RIGHT);
	Push(SDL_MOUSEBUTTONDOWN, 300, 90, SDL_BUTTON_X1);
	Push(SDL_MOUSEMOTION, 600, 450);
	Events::Pump();
	const std::vector<Mouse::ButtonEvent>& events = Mouse::ButtonEvents();
	CHECK(events.size() == 3, "three buttons went down or up");
	if (events.size() == 3) {
		CHECK(events[0].button == Mouse::BUTTON_LEFT && events[0].pressed
			&& events[0].where.x == 10 && events[0].where.y == 20, "the first click");
		CHECK(!events[1].pressed && events[1].where.x == 11, "its end");
		CHECK(events[2].button == Mouse::BUTTON_RIGHT && events[2].pressed
			&& events[2].where.x == 100 && events[2].where.y == 30, "the second click");
	}
	CHECK(Mouse::Position().x == 200 && Mouse::Position().y == 150, "the position");
	CHECK(Mouse::IsButtonDown(Mouse::BUTTON_RIGHT) && !Mouse::IsButtonDown(Mouse::BUTTON_LEFT),
		"the buttons that are down");

	PushWindow(SDL_WINDOWEVENT_ENTER);
	Events::Pump();
	CHECK(Mouse::ButtonEvents().empty(), "a click is reported once");
	CHECK(Mouse::IsButtonDown(Mouse::BUTTON_RIGHT), "a button stays down");
	CHECK(Mouse::IsInWindow(), "in the window");
	PushWindow(SDL_WINDOWEVENT_LEAVE);
	Events::Pump();
	CHECK(!Mouse::IsInWindow(), "out of the window");

	GraphicsEngine::Destroy();
	if (sFailures == 0)
		std::printf("MouseTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
