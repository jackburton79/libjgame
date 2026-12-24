// The smallest program that uses the library: a window with some text, until
// the window is closed or Escape is pressed.
//
//   g++ -std=c++17 examples/minimal.cpp $(pkg-config --cflags --libs jgame) -o minimal
#include <jgame/jgame.h>
#include <jgame/Main.h>

using namespace jgame;

// (main() with its arguments: on Android and Windows SDL calls it by that name)
int
main(int, char**)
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
		screen->Clear(screen->MapRGBColor(20, 20, 60));
		Canvas canvas(screen);
		Font::Builtin().DrawCentered(canvas, 160, 90, "HELLO JGAME",
			screen->MapRGBColor(255, 255, 255), 4);
		gfx->Update();
		Timer::Wait(16);
	}

	Timer::TearDown();
	GraphicsEngine::Destroy();
	return 0;
}
