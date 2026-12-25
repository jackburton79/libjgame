/*
 * TouchControls.h
 *
 * A stick and some buttons on the screen, for phones and tablets. They press keys,
 * so a game that reads the keyboard only has to choose a layout and to call Draw()
 * in each frame, before GraphicsEngine::Update().
 *
 * The stick holds the arrow keys. It appears where the finger touches, inside its
 * area. All the coordinates are in the pixels of the screen bitmap.
 */
#pragma once

#include <jgame/GraphicsDefs.h>
#include <jgame/Keyboard.h>

#include <string>

union SDL_Event;

namespace jgame {

class Bitmap;
class Canvas;

class TouchControls {
public:
	enum Mode {
		// Shown when the screen is touched, hidden when a keyboard or a game controller
		// is used
		MODE_AUTO,
		// Always shown. The mouse works as a finger, to try them on a computer.
		MODE_ON,
		MODE_OFF
	};
	static void SetMode(Mode mode);
	static Mode GetMode();
	// Whether the controls are shown
	static bool IsActive();

	// Sets where the stick can be touched, and its radius
	static void SetStick(const GFX::rect& area, uint16 radius);
	static void RemoveStick();
	// Adds a round button that holds `key`, and `key2` if there is one
	static void AddButton(int16 x, int16 y, uint16 radius, Keyboard::Key key,
		Keyboard::Key key2 = Keyboard::KEY_NONE, const char* label = nullptr);
	static void RemoveButtons();
	// The key pressed by a touch outside the stick and the buttons
	static void SetTapKey(Keyboard::Key key);

	// A stick on the left and the buttons of a game controller on the right (see
	// Gamepad.h), for a screen of `width` x `height` pixels
	static void UseDefaultLayout(uint16 width, uint16 height);

	// The origin of the canvas must be (0, 0)
	static void Draw(Canvas& canvas);
	[[deprecated("use the one with a Canvas")]]
	static void Draw(Bitmap* target);

private:
	friend class Events;
	friend class Keyboard;
	static void _BeginFrame();
	static void _HandleEvent(const union SDL_Event& event);
	static bool _IsKeyDown(int key);
};

} // namespace jgame
