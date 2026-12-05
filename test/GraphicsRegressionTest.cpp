// Bugs that were in the bitmaps, the polygons, GraphicsEngine and SoundBuffer:
// each check failed (or crashed, or hung) before its fix.
#include <jgame/Bitmap.h>
#include <jgame/GraphicsEngine.h>
#include <jgame/Polygon.h>
#include <jgame/SoundEngine.h>

#include <SDL.h>

#include <cstdio>
#include <cstdlib>
#include <stdexcept>

using namespace jgame;

static int sFailures = 0;

#define CHECK(cond, msg) \
	do { \
		if (!(cond)) { \
			std::printf("FAIL: %s\n", msg); \
			sFailures++; \
		} \
	} while (0)


static void
TestPolygon()
{
	Polygon polygon;
	polygon.AddPoint(100, 100);
	polygon.AddPoint(200, 100);
	polygon.AddPoint(200, 200);
	const GFX::rect frame = polygon.Frame();
	CHECK(frame.x == 100 && frame.y == 100 && frame.w == 100 && frame.h == 100,
		"the frame is the points'");

	Polygon other;
	other.AddPoint(1, 1);
	other = polygon;
	Polygon& same = other;
	other = same;
	CHECK(other.CountPoints() == 3 && other.PointAt(2).y == 200, "assignment");
}


static void
TestCircles()
{
	Bitmap* bitmap = new Bitmap(64, 64, 32);
	bitmap->Clear(0);
	bitmap->StrokeCircle(32, 32, 0, 1);		// used to go on for ever
	CHECK(bitmap->GetPixel(32, 32) == 1, "a circle of radius 0 is a point");

	bitmap->Clear(0);
	bitmap->FillCircle(32, 32, 20, 1);
	int holes = 0;
	for (int y = -18; y <= 18; y++) {
		for (int x = -18; x <= 18; x++) {
			if (x * x + y * y <= 18 * 18 && bitmap->GetPixel(32 + x, 32 + y) != 1)
				holes++;
		}
	}
	CHECK(holes == 0, "a filled circle has no holes");
	CHECK(bitmap->GetPixel(32 + 20, 32) == 0, "and stops at its radius");
	bitmap->Release();
}


static void
TestBitmaps()
{
	Bitmap* bitmap = new Bitmap(4, 3, 32);
	const uint32 pixels[12] = { 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3 };
	bitmap->ImportData(pixels, 4, 3);
	CHECK(bitmap->GetPixel(3, 2) == 3, "ImportData with 32 bit pixels");
	bitmap->ImportData(pixels, 4, 100);		// more rows than fit: left out
	bitmap->Flip();
	CHECK(bitmap->GetPixel(0, 0) == 3 && bitmap->GetPixel(0, 2) == 1, "Flip");

	GFX::Palette palette;
	bitmap->SetPalette(palette);		// no palette: nothing to do
	bitmap->GetPalette(palette);
	bitmap->Release();

	uint32 data[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9 };
	Bitmap* wrapper = new DataBitmap(data, 4, 3, 32, false);
	CHECK(wrapper->Pitch() == 16 && wrapper->GetPixel(3, 2) == 9, "DataBitmap's pitch");
	wrapper->Release();
}


static void
TestMirrorCache()
{
	Bitmap* bitmap = new Bitmap(4, 1, 32);
	bitmap->Clear(0);
	bitmap->PutPixel(0, 0, 1);
	Bitmap* mirrored = bitmap->GetMirrored();
	CHECK(mirrored->GetPixel(3, 0) == 1, "mirrored copy");

	bitmap->PutPixel(1, 0, 2);
	CHECK(bitmap->GetMirrored()->GetPixel(2, 0) == 0, "the copy is kept");
	bitmap->InvalidateMirror();
	CHECK(bitmap->GetMirrored() == mirrored, "made again in the same object");
	CHECK(mirrored->GetPixel(2, 0) == 2 && mirrored->GetPixel(3, 0) == 1,
		"with the new contents");

	// An acquired copy outlives the original
	mirrored->Acquire();
	bitmap->Release();
	CHECK(mirrored->RefCount() == 1 && mirrored->GetPixel(3, 0) == 1,
		"an acquired copy survives");
	mirrored->Release();
}


static void
TestSoundBuffer()
{
	SoundBuffer buffer(false, true, 22050, 7);
	uint8 out[8];
	for (int i = 0; i < 20; i++) {
		buffer.AddSample((sint16)i);
		CHECK(buffer.ConsumeSamples(out, 2) == 2, "a sample comes back");
	}
	bool full = false;
	try {
		for (int i = 0; i < 20; i++)
			buffer.AddSample(1);
	} catch (std::runtime_error&) {
		full = true;
	}
	CHECK(full, "overflow is reported");
	CHECK(buffer.AvailableData() > 0, "and a full buffer keeps its data");
}


int
main()
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
	TestPolygon();
	TestCircles();
	TestBitmaps();
	TestMirrorCache();
	TestSoundBuffer();

	// Destroyed without ever setting a video mode
	CHECK(GraphicsEngine::Initialize(), "GraphicsEngine::Initialize()");
	GraphicsEngine::Get()->SetFade(100);
	GraphicsEngine::Get()->Update();
	GraphicsEngine::Destroy();

	if (sFailures == 0)
		std::printf("GraphicsRegressionTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
