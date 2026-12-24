/*
 * Mouse.cpp
 */

#include <jgame/Mouse.h>

#include <SDL.h>

namespace jgame {


static std::vector<Mouse::ButtonEvent> sButtonEvents;
static bool sDown[Mouse::BUTTON_COUNT];
static GFX::point sPosition;
static bool sInWindow = false;


/* static */
const std::vector<Mouse::ButtonEvent>&
Mouse::ButtonEvents()
{
	return sButtonEvents;
}


/* static */
GFX::point
Mouse::Position()
{
	return sPosition;
}


/* static */
bool
Mouse::IsButtonDown(Button button)
{
	return sDown[button];
}


/* static */
bool
Mouse::IsInWindow()
{
	return sInWindow;
}


/* static */
void
Mouse::_BeginFrame()
{
	sButtonEvents.clear();
}


// (SDL has already put the coordinates in the pixels of the screen)
/* static */
void
Mouse::_HandleEvent(const SDL_Event& event)
{
	switch (event.type) {
		case SDL_MOUSEMOTION:
			sPosition = GFX::point(event.motion.x, event.motion.y);
			break;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
		{
			sPosition = GFX::point(event.button.x, event.button.y);
			Button button;
			if (event.button.button == SDL_BUTTON_LEFT)
				button = BUTTON_LEFT;
			else if (event.button.button == SDL_BUTTON_MIDDLE)
				button = BUTTON_MIDDLE;
			else if (event.button.button == SDL_BUTTON_RIGHT)
				button = BUTTON_RIGHT;
			else
				break;
			sDown[button] = event.type == SDL_MOUSEBUTTONDOWN;
			sButtonEvents.push_back({ button, sDown[button], sPosition });
			break;
		}
		case SDL_WINDOWEVENT:
			if (event.window.event == SDL_WINDOWEVENT_ENTER)
				sInWindow = true;
			else if (event.window.event == SDL_WINDOWEVENT_LEAVE)
				sInWindow = false;
			break;
		default:
			break;
	}
}

} // namespace jgame
