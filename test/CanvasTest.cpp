// Canvas: where the blits end up with an origin and a clipping, and what is
// transparent.
#include <jgame/Bitmap.h>
#include <jgame/Canvas.h>
#include <jgame/GraphicsEngine.h>

#include <SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace jgame;

static int sFailures = 0;

#define CHECK(cond, ...) \
	do { \
		if (!(cond)) { \
			std::printf("FAIL: "); \
			std::printf(__VA_ARGS__); \
			std::printf("\n"); \
			sFailures++; \
		} \
	} while (0)

static const int kSize = 16;


static Bitmap*
NewBitmap(int width, int height, int depth)
{
	Bitmap* bitmap = new Bitmap(width, height, depth);
	if (depth == 8) {
		GFX::Palette palette;
		for (int c = 0; c < 256; c++)
			palette.colors[c] = GFX::Color(c, c, c);
		bitmap->SetPalette(palette);
	}
	bitmap->Clear(bitmap->MapRGBColor(0, 0, 0));
	return bitmap;
}


// The rect that holds all the pixels that are not black, and how many they are
struct Drawn {
	int left = kSize, top = kSize, right = 0, bottom = 0, count = 0;

	explicit Drawn(const Bitmap* bitmap)
	{
		for (int y = 0; y < bitmap->Height(); y++) {
			for (int x = 0; x < bitmap->Width(); x++) {
				if (bitmap->GetPixel(x, y) == 0)
					continue;
				left = std::min(left, x);
				top = std::min(top, y);
				right = std::max(right, x + 1);
				bottom = std::max(bottom, y + 1);
				count++;
			}
		}
	}

	bool Is(int l, int t, int r, int b) const
	{
		return left == l && top == t && right == r && bottom == b
			&& count == (r - l) * (b - t);
	}
};


static bool
SamePixels(const Bitmap* a, const Bitmap* b)
{
	for (int y = 0; y < a->Height(); y++) {
		for (int x = 0; x < a->Width(); x++) {
			if (a->GetPixel(x, y) != b->GetPixel(x, y))
				return false;
		}
	}
	return true;
}


static void
TestOriginAndClip()
{
	Bitmap* target = NewBitmap(kSize, kSize, 32);
	Bitmap* sprite = NewBitmap(4, 4, 32);
	sprite->Clear(sprite->MapRGBColor(255, 255, 255));
	auto drawn = [&]() {
		const Drawn result(target);
		target->Clear(0);
		return result;
	};

	{
		Canvas canvas(target);
		CHECK(canvas.Blit(sprite, GFX::point(3, 5)), "Blit() failed");
		CHECK(drawn().Is(3, 5, 7, 9), "Blit() at a point");
		canvas.Blit(sprite, GFX::rect(1, 1, 2, 3), GFX::point(3, 5));
		CHECK(drawn().Is(3, 5, 5, 8), "Blit() of a part");
		canvas.Blit(sprite, GFX::point(-2, -3));
		CHECK(drawn().Is(0, 0, 2, 1), "Blit() over the left top corner");
		CHECK(canvas.Blit(sprite, GFX::point(100, 100)), "out of the bitmap is not a failure");
		CHECK(drawn().count == 0, "drawn out of the bitmap");

		canvas.SetOrigin(GFX::point(2, 1));
		canvas.Blit(sprite, GFX::point(3, 5));
		CHECK(drawn().Is(5, 6, 9, 10), "Blit() with an origin");

		// From (4, 4) in the bitmap, wherever the origin goes afterwards
		canvas.SetClipping(GFX::rect(2, 3, 5, 5));
		canvas.SetOrigin(GFX::point(0, 0));
		canvas.Blit(sprite, GFX::point(2, 2));
		CHECK(drawn().Is(4, 4, 6, 6), "Blit() with a clipping");
		canvas.BlitScaled(sprite, GFX::rect(0, 0, 16, 16));
		CHECK(drawn().Is(4, 4, 9, 9), "BlitScaled() with a clipping");

		// The clipping is the canvas', not the bitmap's
		target->FillRect(GFX::rect(0, 0, 16, 16), 0xFFFFFF);
		CHECK(drawn().Is(0, 0, 16, 16), "the clipping stayed on the bitmap");
		Canvas other(target);
		other.SetClipping(GFX::rect(0, 0, 1, 1));
		other.Blit(sprite, GFX::point(0, 0));
		CHECK(drawn().Is(0, 0, 1, 1), "a second canvas");
		canvas.Blit(sprite, GFX::point(2, 2));
		CHECK(drawn().Is(4, 4, 6, 6), "the second canvas changed the clipping of the first");

		canvas.SetClipping(GFX::rect(100, 100, 5, 5));
		CHECK(canvas.Blit(sprite, GFX::point(2, 2)), "out of the clipping is not a failure");
		CHECK(canvas.BlitScaled(sprite, GFX::rect(0, 0, 16, 16)), "nor is it for BlitScaled()");
		CHECK(drawn().count == 0, "drawn with the clipping out of the bitmap");
		canvas.SetClipping(GFX::rect(3, 3, 0, 0));
		canvas.Blit(sprite, GFX::point(2, 2));
		CHECK(drawn().count == 0, "drawn with an empty clipping");
		canvas.ClearClipping();
		canvas.Blit(sprite, GFX::point(2, 2));
		CHECK(drawn().Is(2, 2, 6, 6), "the clipping stayed after ClearClipping()");

		// Coordinates that don't fit in 16 bits together
		canvas.SetOrigin(GFX::point(30000, 30000));
		canvas.Blit(sprite, GFX::point(30000, 30000));
		canvas.SetClipping(GFX::rect(30000, 30000, 10, 10));
		canvas.SetOrigin(GFX::point(0, 0));
		canvas.Blit(sprite, GFX::point(0, 0));
		CHECK(drawn().count == 0, "the coordinates went around");
	}
	CHECK(target->RefCount() == 1, "the canvas didn't give the bitmap back");
	sprite->Release();
	target->Release();
}


// The transparent colour stays transparent, stretched or not, with every depth
static void
TestScaled(int depth, int targetDepth)
{
	Bitmap* sprite = NewBitmap(2, 2, depth);
	const uint32 key = sprite->MapRGBColor(8, 8, 8);
	sprite->Clear(sprite->MapRGBColor(248, 248, 248));
	sprite->PutPixel(0, 0, key);
	sprite->SetColorKey(key);
	Bitmap* target = NewBitmap(kSize, kSize, targetDepth);

	Canvas canvas(target);
	const GFX::rect dest(2, 2, 8, 8);
	CHECK(canvas.BlitScaled(sprite, dest), "%d to %d bit: BlitScaled() failed: %s",
		depth, targetDepth, SDL_GetError());
	CHECK(target->GetPixel(3, 3) == 0, "%d to %d bit: the transparent colour was drawn",
		depth, targetDepth);
	CHECK(Drawn(target).count == 48, "%d to %d bit: %d pixels drawn, not 48",
		depth, targetDepth, Drawn(target).count);
	uint8 r, g, b;
	target->GetRGBColor(target->GetPixel(9, 9), r, g, b);
	CHECK(r >= 240 && g >= 240 && b >= 240, "%d to %d bit: the colour is %d,%d,%d",
		depth, targetDepth, r, g, b);

	target->Clear(0);
	canvas.BlitScaled(sprite, GFX::rect(1, 1, 1, 1), GFX::rect(4, 4, 3, 5));
	CHECK(Drawn(target).Is(4, 4, 7, 9), "%d to %d bit: a part, stretched", depth, targetDepth);
	CHECK(!canvas.BlitScaled(sprite, GFX::rect(1, 1, 2, 2), dest),
		"a source rect out of the bitmap");

	target->Release();
	sprite->Release();
}


// Clipping cuts the stretched picture, it doesn't change it
static void
TestScaledClip()
{
	Bitmap* sprite = NewBitmap(5, 5, 32);
	for (int i = 0; i < 25; i++)
		sprite->PutPixel(i % 5, i / 5, 10 * i + 5);
	Bitmap* whole = NewBitmap(kSize, kSize, 32);
	Bitmap* pieces = NewBitmap(kSize, kSize, 32);
	const GFX::rect dest(1, 1, 13, 12);
	Canvas(whole).BlitScaled(sprite, dest);
	Canvas canvas(pieces);
	for (int y = 0; y < kSize; y += 3) {
		for (int x = 0; x < kSize; x += 3) {
			canvas.SetClipping(GFX::rect(x, y, 3, 3));
			canvas.BlitScaled(sprite, dest);
		}
	}
	CHECK(SamePixels(whole, pieces), "BlitScaled() in pieces is not like in one go");
	whole->Release();
	pieces->Release();
	sprite->Release();
}


// 8 bit bitmaps with the same palette: the pixels are copied as they are, even
// where the palette has the same colour twice
static void
TestIndexed()
{
	GFX::Palette palette;
	for (int c = 0; c < 256; c++)
		palette.colors[c] = GFX::Color(c / 2, c / 2, c / 2);
	Bitmap* sprite = new Bitmap(4, 1, 8);
	Bitmap* target = new Bitmap(8, 1, 8);
	sprite->SetPalette(palette);
	target->SetPalette(palette);
	const uint32 pixels[] = { 0, 5, 101, 200 };
	for (int x = 0; x < 4; x++)
		sprite->PutPixel(x, 0, pixels[x]);
	sprite->SetColorKey((uint32)0);

	target->Clear(99);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	const uint32 expected[] = { 99, 5, 101, 200 };
	for (int x = 0; x < 4; x++)
		CHECK(target->GetPixel(x, 0) == expected[x], "indexed: %u at %d", target->GetPixel(x, 0), x);
	target->Clear(99);
	Canvas(target).BlitScaled(sprite, GFX::rect(0, 0, 8, 1));
	for (int x = 0; x < 8; x++)
		CHECK(target->GetPixel(x, 0) == expected[x / 2], "indexed, scaled: %u at %d",
			target->GetPixel(x, 0), x);
	target->Release();
	sprite->Release();
}


static void
TestMasked()
{
	Bitmap* sprite = NewBitmap(8, 8, 32);
	sprite->Clear(0xFFFFFF);
	// The left half lets everything through, then two columns shade, then nothing
	Bitmap* mask = new Bitmap(8, 8, 8);
	for (int y = 0; y < 8; y++) {
		for (int x = 0; x < 8; x++) {
			mask->PutPixel(x, y, x < 4 ? GraphicsEngine::MASK_NO_MASK
				: x < 6 ? GraphicsEngine::MASK_SHADE : GraphicsEngine::MASK_COMPLETELY);
		}
	}
	Bitmap* target = NewBitmap(kSize, kSize, 32);
	Canvas canvas(target);
	canvas.SetOrigin(GFX::point(1, 1));
	CHECK(canvas.BlitMasked(sprite, GFX::point(2, 2), mask, GFX::point(0, 0)),
		"BlitMasked() failed");
	CHECK(Drawn(target).count == 4 * 8 + 4, "BlitMasked(): %d pixels", Drawn(target).count);
	CHECK(target->GetPixel(3, 3) != 0 && target->GetPixel(7, 3) != 0
		&& target->GetPixel(8, 3) == 0 && target->GetPixel(9, 3) == 0, "BlitMasked(): the first row");

	target->Clear(0);
	canvas.BlitMasked(sprite, GFX::point(2, 2), mask, GFX::point(2, 0));
	CHECK(Drawn(target).count == 2 * 8 + 4, "BlitMasked() with another origin of the mask");

	target->Clear(0);
	canvas.SetClipping(GFX::rect(3, 3, 2, 2));
	canvas.BlitMasked(sprite, GFX::point(2, 2), mask, GFX::point(0, 0));
	CHECK(Drawn(target).Is(4, 4, 6, 6), "BlitMasked() with a clipping");
	CHECK(!canvas.BlitMasked(sprite, GFX::point(0, 0), sprite, GFX::point(0, 0)),
		"a mask that is not 8 bit");

	target->Release();
	mask->Release();
	sprite->Release();
}


// The clipping of the engine holds for the canvas too
static void
TestEngineClipping()
{
	if (!GraphicsEngine::Initialize()) {
		CHECK(false, "cannot initialize the graphics engine");
		return;
	}
	GraphicsEngine* gfx = GraphicsEngine::Get();
	gfx->SetVideoMode(kSize, kSize, 32, GraphicsEngine::VIDEOMODE_WINDOWED);
	Bitmap* screen = gfx->ScreenBitmap();
	screen->Clear(0);
	Bitmap* sprite = NewBitmap(kSize, kSize, 32);
	sprite->Clear(0xFFFFFF);

	const GFX::rect engineClip(4, 4, 8, 8);
	gfx->SetClipping(&engineClip);
	{
		Canvas canvas(screen);
		canvas.SetClipping(GFX::rect(0, 0, 6, 6));
		canvas.Blit(sprite, GFX::point(0, 0));
		CHECK(Drawn(screen).Is(4, 4, 6, 6), "the two clippings together");
	}
	screen->FillRect(GFX::rect(0, 0, kSize, kSize), 0xFFFFFF);
	CHECK(Drawn(screen).Is(4, 4, 12, 12), "the canvas changed the engine's clipping");

	sprite->Release();
	GraphicsEngine::Destroy();
}


int
main()
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);

	TestOriginAndClip();
	const int depths[] = { 8, 16, 24, 32 };
	for (int depth : depths) {
		for (int targetDepth : depths)
			TestScaled(depth, targetDepth);
	}
	TestScaledClip();
	TestIndexed();
	TestMasked();
	TestEngineClipping();

	if (sFailures == 0)
		std::printf("CanvasTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
