/*
 * Gamepad.h
 *
 * Game controllers. They press keys, so a game that reads the keyboard works with
 * them too:
 *
 *   left stick, D-pad     Up, Down, Left, Right
 *   A                     Space and Return
 *   B, right trigger      X
 *   X                     E
 *   Y                     R
 *   Start                 P
 *   Back                  Escape
 */
#pragma once

union SDL_Event;

namespace jgame {

class Gamepad {
public:
	static bool IsConnected();

private:
	friend class Events;
	friend class Keyboard;
	static void _Initialize();
	static void _HandleEvent(const union SDL_Event& event);
	static void _Handle(const union SDL_Event& event);
	static bool _IsKeyDown(int key);
};

} // namespace jgame
