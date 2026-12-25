/*
 * Platform.h
 */
#pragma once

#include <string>

namespace jgame {

class Platform {
public:
	// Whether it runs on Android or iOS
	static bool IsMobile();
	// Call it after GraphicsEngine::Initialize()
	static bool HasTouchScreen();

	// The folder for saved games and options, with a '/' at the end. It is created if it
	// doesn't exist. Empty if there is none. `organization` can be empty.
	static std::string UserDataDirectory(const char* organization, const char* application);
};

} // namespace jgame
