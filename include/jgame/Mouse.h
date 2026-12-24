/*
 * Mouse.h
 *
 * What the mouse did up to the last Events::Pump(), in the pixels of the game's
 * screen, whatever the size of the window. A finger on a touch screen counts as
 * the left button.
 *
 *   Events::Pump();
 *   for (const Mouse::ButtonEvent& event : Mouse::ButtonEvents()) {
 *       if (event.button == Mouse::BUTTON_LEFT && event.pressed)
 *           Click(event.where);
 *   }
 */
#pragma once

#include <jgame/GraphicsDefs.h>

#include <vector>

union SDL_Event;

namespace jgame {

class Mouse {
public:
	enum Button { BUTTON_LEFT, BUTTON_MIDDLE, BUTTON_RIGHT, BUTTON_COUNT };

	struct ButtonEvent {
		Button button;
		bool pressed;		// false when it was released
		GFX::point where;	// where the mouse was then
	};

	// The buttons that went down or up since the Pump() before, in order: with the
	// place of each, as the mouse may have moved on
	static const std::vector<ButtonEvent>& ButtonEvents();

	// Where it is now. It can be out of the screen, where the window has borders.
	static GFX::point Position();
	static bool IsButtonDown(Button button);
	// Whether it is over the window: Position() stays the last one if it isn't
	static bool IsInWindow();

private:
	friend class Events;
	static void _BeginFrame();
	static void _HandleEvent(const SDL_Event& event);
};

} // namespace jgame
