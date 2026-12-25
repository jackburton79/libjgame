/*
 * SDLCompat.h
 *
 * Not installed: only for the library's own sources.
 */
#pragma once

#include <SDL.h>

namespace jgame {

// Whether this SDL2 is really sdl2-compat, on top of SDL 3: what Homebrew and
// some Linux distributions have. Its versions go from x.y.50.
inline bool
IsSDL2Compat()
{
	SDL_version version;
	SDL_GetVersion(&version);
	return version.patch >= 50;
}

} // namespace jgame
