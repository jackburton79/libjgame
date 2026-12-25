/*
 * Events.h
 */

#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {

// Call Pump() once per frame: it updates Keyboard, Mouse and the other input
// classes, and runs the callbacks of the timers.
class Events {
public:
	// Waits up to `maxWait` milliseconds for an event, if there are none
	static void Pump(uint32 maxWait = 0);

	static bool QuitRequested();
	static void RequestQuit();

	// For phones and tablets: pause and save the game when it goes to the background,
	// because the system may close it. WentToBackground() and CameToForeground() are
	// true until the next Pump(). On other systems they are always false.
	static bool IsInBackground();
	static bool WentToBackground();
	static bool CameToForeground();
};

} // namespace jgame
