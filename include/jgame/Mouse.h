/*
 * Mouse.h
 *
 * The mouse, in the pixels of the screen bitmap. On a touch screen a finger works as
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
		bool pressed;		// false: released
		GFX::point where;
	};

	// The buttons pressed and released since the last Events::Pump(), in order
	static const std::vector<ButtonEvent>& ButtonEvents();

	// It can be outside the screen, if the window has black borders
	static GFX::point Position();
	static bool IsButtonDown(Button button);
	static bool IsInWindow();

private:
	friend class Events;
	static void _BeginFrame();
	static void _HandleEvent(const SDL_Event& event);
};

} // namespace jgame
