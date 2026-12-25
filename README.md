[![build](https://github.com/jackburton79/libjgame/actions/workflows/c-cpp.yml/badge.svg)](https://github.com/jackburton79/libjgame/actions/workflows/c-cpp.yml)

# libjgame

A small C++17 library for 2D games, built on top of
[SDL2](https://www.libsdl.org/). It has the code my own games share: a window to
draw in, input, sound, timers and a few support classes.

It runs on Linux, macOS and Android.

## What's in it

| Module      | Main classes |
|-------------|--------------|
| `graphics/` | `GraphicsEngine` (window and screen), `Bitmap`, `Canvas` (drawing), `Font` |
| `audio/`    | `SoundEngine` (sounds and music), `Synth` (sound effects from a text description) |
| `input/`    | `Events`, `Keyboard`, `Mouse`, `Gamepad`, `TouchControls` (on-screen buttons) |
| `timers/`   | `Timer` |
| `streams/`  | `FileStream`, `MemoryStream`, `StringStream`, `EncryptedStream` |
| `support/`  | `Path`, `Platform`, `Log`, `Rng`, zlib decompression, reference counting |

Each class is described in its header, in `include/jgame/`.

## Building

You need a C++17 compiler, GNU Make, SDL2 and zlib.

```sh
sudo apt install build-essential libsdl2-dev zlib1g-dev   # Debian, Ubuntu
brew install sdl2                                         # macOS
```

Then:

```sh
make
sudo make install     # in /usr/local, or PREFIX=...
```

`make DEBUG=1` makes a debug build, `make test` runs the tests.

## Using it in a game

With pkg-config, once installed:

```sh
g++ -std=c++17 mygame.cpp $(pkg-config --cflags --libs jgame) -o mygame
```

With CMake, from a copy or a submodule in your project:

```cmake
add_subdirectory(libjgame)
target_link_libraries(mygame PRIVATE jgame)
```

This program opens a window and writes some text in it:

```cpp
#include <jgame/jgame.h>
#include <jgame/Main.h>

using namespace jgame;

int main(int, char**)
{
	// A screen of 320 by 200 pixels, three times bigger in the window
	if (!GraphicsEngine::Initialize("jgame", 320, 200, 3, GraphicsEngine::VIDEOMODE_PIXELATED)
		|| !Timer::Initialize())
		return 1;

	GraphicsEngine* gfx = GraphicsEngine::Get();
	while (!Events::QuitRequested()) {
		Events::Pump();
		if (Keyboard::WasKeyPressed(Keyboard::KEY_ESCAPE))
			Events::RequestQuit();

		Bitmap* screen = gfx->ScreenBitmap();
		Canvas canvas(screen);
		canvas.Clear(GFX::Color(20, 20, 60));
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

More examples are in [`examples/`](examples).

## Drawing

Images are `Bitmap`s, and so is the screen. To draw on one, make a `Canvas`:

```cpp
Canvas canvas(gfx->ScreenBitmap());
canvas.Clear(GFX::Color(40, 40, 60));
canvas.FillRect(GFX::rect(10, 10, 50, 20), GFX::Color(200, 0, 0));
canvas.Blit(sprite, GFX::point(80, 10));
canvas.BlitScaled(sprite, GFX::rect(80, 40, 32, 32));
Font::Builtin().DrawText(canvas, 10, 60, "HELLO", white);
```

To draw inside a window or a panel, move the origin and set a clipping:

```cpp
Canvas canvas(gfx->ScreenBitmap());
canvas.SetOrigin(panel.LeftTop());
canvas.SetClipping(GFX::rect(0, 0, panel.w, panel.h));
canvas.Blit(icon, GFX::point(4, 4));     // 4 pixels from the corner of the panel
```

## Notes

- The file with `main()` must include `<jgame/Main.h>`, and `main()` must have
  its arguments: `int main(int argc, char** argv)`.
- Everything is in the `jgame` namespace.
- To build a game for Android, see [`android/README.md`](android/README.md).
- To move a game from libjgame 3.x to 4.0, see [`MIGRATING.md`](MIGRATING.md).

## License

[MIT](LICENSE)
