[![build](https://github.com/jackburton79/libjgame/actions/workflows/c-cpp.yml/badge.svg)](https://github.com/jackburton79/libjgame/actions/workflows/c-cpp.yml)

# libjgame

A small C++17 library of building blocks for 2D games, built on top of
[SDL2](https://www.libsdl.org/). It is the common code shared by my own game
projects: windowing and software drawing, input, sound, timers and a handful of
support classes.

It is a static library (`libjgame.a`). All the public headers are in
`include/jgame/` (one flat directory, no per-module subdirectories) and
everything is in the `jgame` namespace (`jgame::Bitmap`, `jgame::Timer`,
`jgame::GFX::Color`...).

```cpp
#include <jgame/jgame.h>      // everything...
#include <jgame/Bitmap.h>     // ...or just what you need

using namespace jgame;
```

The file that defines `main()` also includes `<jgame/Main.h>` (not part of
`jgame.h`): on Windows and Android SDL renames `main()` to `SDL_main()`, and
this header declares it the way SDL needs. `main()` must then have its
arguments, `int main(int argc, char** argv)`: SDL looks for one with them.

## Modules

The sources are grouped in a directory per module; the headers named here are in
`include/jgame/`.

| Sources     | What it provides |
|-------------|------------------|
| `graphics/` | `GraphicsEngine` (window, renderer, video modes, screen scaling, fade, screenshots), `Bitmap` (software surface: pixels, colour key, alpha, palettes, BMP files), `Canvas`, which draws on a bitmap with an origin and a clipping of its own (blits, plain, scaled and masked; lines, rects, circles and polygons, filled with a `Pattern` too), `Polygon`, and text: `Font`, the interface a font has to implement (so a game can use fonts of its own), `FontLoader`, where fonts come from, and a tiny built-in 3x5 pixel font that needs no font files (`Font::Builtin()`). |
| `audio/`    | `SoundEngine`, one audio device that mixes a music stream, up to 8 overlapping one-shot samples and a raw ring buffer, with volume and fades; `AudioStream`, the interface for streamed music; `Synth`, a small synthesiser that turns a text "recipe" into sound effects, with no audio files and no audio device required. |
| `input/`    | `Events`, the per-frame event pump, quit handling and, on phones and tablets, the program going to the background and back; `Keyboard`, polled key state independent from SDL (a phone's Back key is Escape); `Gamepad`, game controllers as keys: `Keyboard` answers for the keys a pad stands for, so a game that reads the keyboard works with a pad as it is (the mapping is in `Gamepad.h`); `TouchControls`, a stick and buttons drawn on a touch screen, that press keys the same way. |
| `timers/`   | `Timer`: named timers, one-shot and periodic callbacks, tick counting and frame-rate sync helpers. |
| `streams/`  | A `Stream` abstraction with file, memory and string implementations, plus `EncryptedStream`, a wrapper that decrypts another stream with a key. |
| `support/`  | Basic types (`SupportDefs.h`), reference counting (`Referenceable`, `Reference<T>`), `Path`, `Platform` (which system it is, and the folder where the user's files go on each), `Log`, `Bytes`, zlib decompression (`ZLibDecompressor`), `Rng`, a small deterministic and portable header-only random generator, and assorted utilities. |

## Requirements

- A C++17 compiler (GCC or Clang)
- SDL2 development files (`sdl2-config` must be in your `PATH`)
- zlib
- GNU Make

On Debian/Ubuntu:

```sh
sudo apt install build-essential libsdl2-dev zlib1g-dev
```

On macOS (Homebrew):

```sh
brew install sdl2
```

The library is built and tested on Linux and macOS by CI. It also builds with
CMake (see below), and for Android: see [Android](#android).

## Building

```sh
make              # builds lib/libjgame.a
make DEBUG=1      # debug build (-g -O0) instead of the default -O3
make clean
```

Warnings are treated as errors (`-Wall -Werror`).

## Tests

```sh
make tests        # builds the test programs in test/
make test         # builds and runs them all
```

`make test` runs every test with SDL's `dummy` video and audio drivers, so no
screen or sound card is needed.

## Using the library in your project

### Installed (recommended)

```sh
make
sudo make install            # PREFIX=/usr/local by default; use PREFIX=... to change it
```

This installs `libjgame.a`, the headers (in `$PREFIX/include/jgame`) and a
`jgame.pc` file for pkg-config, which also brings in SDL2:

```sh
g++ -std=c++17 mygame.cpp $(pkg-config --cflags --libs jgame) -o mygame
```

If the prefix is not one pkg-config looks into, add `$PREFIX/lib/pkgconfig` to
`PKG_CONFIG_PATH`. `make uninstall` removes everything.

### With CMake

`CMakeLists.txt` builds the same library (and the tests, when it is the top
project: `ctest` runs them). In a CMake project:

```cmake
add_subdirectory(libjgame)
target_link_libraries(mygame PRIVATE jgame)
```

It uses the SDL2 target the project has (`SDL2::SDL2` or `SDL2`), or else the
one installed on the system.

### Without installing

Point the include path at `include` and link the library, SDL2 and zlib:

```sh
g++ -std=c++17 -I/path/to/libjgame/include $(sdl2-config --cflags) \
    mygame.cpp -o mygame \
    -L/path/to/libjgame/lib -ljgame $(sdl2-config --libs) -lz
```

### A minimal program

[`examples/minimal.cpp`](examples/minimal.cpp) opens a window and shows some text:

```cpp
#include <jgame/jgame.h>
#include <jgame/Main.h>

using namespace jgame;

int main(int, char**)
{
	if (!GraphicsEngine::Initialize() || !Timer::Initialize())
		return 1;

	GraphicsEngine* gfx = GraphicsEngine::Get();
	gfx->SetVideoMode(320, 200, 32, GraphicsEngine::VIDEOMODE_PIXELATED);
	gfx->SetWindowSize(960, 600);

	Bitmap* screen = gfx->ScreenBitmap();
	Canvas canvas(screen);
	while (!Events::QuitRequested()) {
		Events::Pump();
		if (Keyboard::WasKeyPressed(Keyboard::KEY_ESCAPE))
			Events::RequestQuit();

		screen->Clear(screen->MapRGBColor(20, 20, 60));
		Font::Builtin().DrawCentered(canvas, 160, 90, "HELLO JGAME",
			screen->MapRGBColor(255, 255, 255), 4);
		gfx->Update();
		Timer::Wait(16);
	}

	Timer::TearDown();
	GraphicsEngine::Destroy();
	return 0;
}
```

The programs in `test/` are also good examples of how each module is used
(for instance `FontTest.cpp`, `SynthTest.cpp` and `EventsTest.cpp`).

## Android

[`android/`](android/README.md) is an Android project that builds any game
made with libjgame into an APK: the game gives a `CMakeLists.txt` and a
`jgame-android.properties`, and `./gradlew assembleDebug` does the rest. For
the touch screen there is `TouchControls`; `Events::WentToBackground()` and
`Platform::UserDataDirectory()` are the other things a game has to care about
there. All of it is in [`android/README.md`](android/README.md).

## License

Released under the [MIT License](LICENSE).
