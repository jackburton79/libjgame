// What a Canvas does: a sprite made pixel by pixel, a pattern, and a small window
// with an origin and a clipping of its own. Close it or press Escape to end.
//
//   g++ -std=c++17 examples/drawing.cpp $(pkg-config --cflags --libs jgame) -o drawing
#include <jgame/jgame.h>
#include <jgame/Main.h>

#include <string>

using namespace jgame;

static const GFX::Color kSky(30, 40, 80);
static const GFX::Color kPanel(60, 60, 70);
static const GFX::Color kBorder(200, 200, 210);
static const GFX::Color kBlack(0, 0, 0);


// The sprites of a game are bitmaps: this one is drawn here, instead of being
// loaded with Bitmap::Load()
static Bitmap*
MakeGem()
{
	static const char* const kRows[] = {
		"..####..",
		".#oo###.",
		"#oo#####",
		"#o######",
		".######.",
		"..####..",
		"...##..."
	};
	Bitmap* gem = new Bitmap(8, 7, 32);
	const uint32 transparent = gem->MapRGBColor(255, 0, 255);
	gem->Clear(transparent);
	gem->SetColorKey(transparent);

	Canvas canvas(gem);
	for (int y = 0; y < 7; y++) {
		for (int x = 0; x < 8; x++) {
			if (kRows[y][x] != '.') {
				canvas.PutPixel(GFX::point(x, y), kRows[y][x] == 'o'
					? GFX::Color(200, 255, 255) : GFX::Color(40, 170, 220));
			}
		}
	}
	return gem;
}


// Everything here is drawn as if the window was the whole screen: the canvas
// moves it to its place and cuts what sticks out
static void
DrawWindow(Bitmap* screen, const GFX::rect& frame, const Bitmap* gem, int scroll)
{
	const GFX::rect bounds(0, 0, frame.w, frame.h);
	Canvas canvas(screen);
	canvas.SetOrigin(frame.LeftTop());
	canvas.SetClipping(bounds);

	canvas.FillRect(bounds, kPanel);
	const uint32 white = screen->MapRGBColor(255, 255, 255);
	for (int row = 0; row < 10; row++) {
		const int y = 6 + row * 14 - scroll;
		canvas.Blit(gem, GFX::point(6, y));
		Font::Builtin().DrawText(canvas, 20, y + 1, "GEM " + std::to_string(row + 1), white);
	}
	canvas.StrokeRect(bounds, kBorder);
}


int
main(int, char**)
{
	if (!GraphicsEngine::Initialize() || !Timer::Initialize())
		return 1;

	GraphicsEngine* gfx = GraphicsEngine::Get();
	gfx->SetWindowCaption("jgame: drawing");
	gfx->SetVideoMode(160, 100, 32, GraphicsEngine::VIDEOMODE_PIXELATED);
	gfx->SetWindowSize(960, 600);

	Bitmap* gem = MakeGem();
	const GFX::rect window(90, 20, 56, 60);
	int frame = 0;
	while (!Events::QuitRequested()) {
		Events::Pump();
		if (Keyboard::WasKeyPressed(Keyboard::KEY_ESCAPE))
			Events::RequestQuit();

		Bitmap* screen = gfx->ScreenBitmap();
		{
			Canvas canvas(screen);
			canvas.FillRect(screen->Frame(), kSky);
			// On its shadow, which lets half of what is under it through
			canvas.FillCircle(GFX::point(42, 72), 16, kBlack, Pattern::Dither(8));
			canvas.BlitScaled(gem, GFX::rect(18, 20, 48, 42));
			canvas.FillRect(GFX::rect(window.x + 3, window.y + 3, window.w, window.h),
				kBlack, Pattern::Dither(8));
		}
		DrawWindow(screen, window, gem, frame / 4 % 85);

		gfx->Update();
		Timer::Wait(16);
		frame++;
	}

	gem->Release();
	Timer::TearDown();
	GraphicsEngine::Destroy();
	return 0;
}
