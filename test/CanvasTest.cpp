// Canvas: where the blits and the shapes end up with an origin and a clipping,
// what is transparent, and the patterns.
#include <jgame/Bitmap.h>
#include <jgame/Canvas.h>
#include <jgame/GraphicsEngine.h>
#include <jgame/Polygon.h>

#include <SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>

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
	Canvas(bitmap).Clear(bitmap->MapRGBColor(0, 0, 0));
	return bitmap;
}


// The rect that holds all the pixels that are not black, and how many they are
struct Drawn {
	int left = kSize, top = kSize, right = 0, bottom = 0, count = 0;

	explicit Drawn(const Bitmap* bitmap)
	{
		for (int y = 0; y < bitmap->Height(); y++) {
			for (int x = 0; x < bitmap->Width(); x++) {
				// (with 32 bits the highest byte is not a colour: SDL 3 sets it)
				if ((bitmap->GetPixel(x, y) & 0xffffff) == 0)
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
	Canvas(sprite).Clear(sprite->MapRGBColor(255, 255, 255));
	auto drawn = [&]() {
		const Drawn result(target);
		Canvas(target).Clear(0);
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
		Canvas(target).FillRect(GFX::rect(0, 0, 16, 16), 0xFFFFFF);
		CHECK(drawn().Is(0, 0, 16, 16), "the clipping stayed on the bitmap");
		Canvas other(target);
		other.SetClipping(GFX::rect(0, 0, 1, 1));
		other.Blit(sprite, GFX::point(0, 0));
		CHECK(drawn().Is(0, 0, 1, 1), "a second canvas");
		canvas.Blit(sprite, GFX::point(2, 2));
		CHECK(drawn().Is(4, 4, 6, 6), "the second canvas changed the clipping of the first");

		canvas.Clear(0xFFFFFF);
		CHECK(drawn().Is(4, 4, 9, 9), "Clear() with a clipping");
		const int x = 5, y = 6;
		canvas.PutPixel({x, y}, 0xFFFFFF);
		CHECK(drawn().Is(5, 6, 6, 7), "a point made of two int");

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


// SDL 3 gets the colours wrong from a bitmap with a colour key and more than 8
// bits to an 8 bit one: whether this SDL does
static bool
KeyToIndexedWorks()
{
	SDL_Surface* source = SDL_CreateRGBSurface(0, 1, 1, 32, 0, 0, 0, 0);
	SDL_Surface* target = SDL_CreateRGBSurface(0, 1, 1, 8, 0, 0, 0, 0);
	const SDL_Color colors[] = { { 0, 0, 0, 255 }, { 255, 255, 255, 255 } };
	SDL_SetPaletteColors(target->format->palette, colors, 0, 2);
	SDL_FillRect(source, nullptr, 0xffffff);
	SDL_SetColorKey(source, SDL_TRUE, 0);
	SDL_BlitSurface(source, nullptr, target, nullptr);
	const bool works = *static_cast<uint8*>(target->pixels) != 0;
	SDL_FreeSurface(source);
	SDL_FreeSurface(target);
	return works;
}


// The transparent colour stays transparent, stretched or not, with every depth
static void
TestScaled(int depth, int targetDepth)
{
	Bitmap* sprite = NewBitmap(2, 2, depth);
	const uint32 key = sprite->MapRGBColor(8, 8, 8);
	Canvas(sprite).Clear(sprite->MapRGBColor(248, 248, 248));
	Canvas(sprite).PutPixel(GFX::point(0, 0), key);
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

	Canvas(target).Clear(0);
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
		Canvas(sprite).PutPixel(GFX::point(i % 5, i / 5), 10 * i + 5);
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
		Canvas(sprite).PutPixel(GFX::point(x, 0), pixels[x]);
	sprite->SetColorKey((uint32)0);

	Canvas(target).Clear(99);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	const uint32 expected[] = { 99, 5, 101, 200 };
	for (int x = 0; x < 4; x++)
		CHECK(target->GetPixel(x, 0) == expected[x], "indexed: %u at %d", target->GetPixel(x, 0), x);
	Canvas(target).Clear(99);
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
	Canvas(sprite).Clear(0xFFFFFF);
	// The left half lets everything through, then two columns shade, then nothing
	Bitmap* mask = new Bitmap(8, 8, 8);
	for (int y = 0; y < 8; y++) {
		for (int x = 0; x < 8; x++) {
			Canvas(mask).PutPixel(GFX::point(x, y), x < 4 ? GraphicsEngine::MASK_NO_MASK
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

	Canvas(target).Clear(0);
	canvas.BlitMasked(sprite, GFX::point(2, 2), mask, GFX::point(2, 0));
	CHECK(Drawn(target).count == 2 * 8 + 4, "BlitMasked() with another origin of the mask");

	Canvas(target).Clear(0);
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
	if (!GraphicsEngine::Initialize("test", kSize, kSize)) {
		CHECK(false, "cannot initialize the graphics engine");
		return;
	}
	GraphicsEngine* gfx = GraphicsEngine::Get();
	Bitmap* screen = gfx->ScreenBitmap();
	Canvas(screen).Clear(0);
	Bitmap* sprite = NewBitmap(kSize, kSize, 32);
	Canvas(sprite).Clear(0xFFFFFF);

	const GFX::rect engineClip(4, 4, 8, 8);
	gfx->SetClipping(&engineClip);
	{
		Canvas canvas(screen);
		canvas.SetClipping(GFX::rect(0, 0, 6, 6));
		canvas.Blit(sprite, GFX::point(0, 0));
		CHECK(Drawn(screen).Is(4, 4, 6, 6), "the two clippings together");
	}
	Canvas(screen).FillRect(GFX::rect(0, 0, kSize, kSize), 0xFFFFFF);
	CHECK(Drawn(screen).Is(4, 4, 12, 12), "the canvas changed the engine's clipping");

	sprite->Release();
	GraphicsEngine::Destroy();
}


static Polygon
NewPolygon()
{
	Polygon polygon;
	polygon.AddPoint(1, 2);
	polygon.AddPoint(13, 1);
	polygon.AddPoint(9, 14);
	polygon.AddPoint(6, 5);
	return polygon;
}


static void
TestShapes(int depth)
{
	Bitmap* target = NewBitmap(kSize, kSize, depth);
	const uint32 white = target->MapRGBColor(255, 255, 255);
	Canvas canvas(target);
	auto drawn = [&]() {
		const Drawn result(target);
		Canvas(target).Clear(target->MapRGBColor(0, 0, 0));
		return result;
	};

	canvas.PutPixel(GFX::point(5, 6), white);
	CHECK(drawn().Is(5, 6, 6, 7), "%d bit: PutPixel()", depth);
	canvas.FillRect(GFX::rect(2, 3, 5, 4), white);
	CHECK(drawn().Is(2, 3, 7, 7), "%d bit: FillRect()", depth);
	canvas.StrokeRect(GFX::rect(2, 3, 5, 4), white);
	CHECK(target->GetPixel(3, 4) == 0, "%d bit: StrokeRect() filled the rect", depth);
	Drawn outline = drawn();
	CHECK(outline.left == 2 && outline.top == 3 && outline.right == 7 && outline.bottom == 7
		&& outline.count == 14, "%d bit: StrokeRect() is not as big as FillRect()", depth);
	canvas.StrokeRect(GFX::rect(2, 3, 1, 1), white);
	CHECK(drawn().Is(2, 3, 3, 4), "%d bit: StrokeRect() of a pixel", depth);
	canvas.StrokeRect(GFX::rect(2, 3, 0, 4), white);
	CHECK(drawn().count == 0, "%d bit: StrokeRect() of an empty rect", depth);

	canvas.StrokeLine(GFX::point(12, 4), GFX::point(3, 4), white);
	CHECK(drawn().Is(3, 4, 13, 5), "%d bit: StrokeLine() misses an end", depth);
	canvas.StrokeLine(GFX::point(3, 9), GFX::point(3, 2), white);
	CHECK(drawn().Is(3, 2, 4, 10), "%d bit: StrokeLine() upright", depth);
	canvas.StrokeLine(GFX::point(1, 1), GFX::point(8, 8), white);
	CHECK(target->GetPixel(5, 5) == white && drawn().count == 8, "%d bit: a diagonal", depth);

	// The same colour, said in the two ways
	canvas.FillRect(GFX::rect(0, 0, 1, 1), GFX::Color(255, 255, 255));
	CHECK(target->GetPixel(0, 0) == white, "%d bit: a GFX::Color", depth);
	drawn();

	// A circle fills up to its own outline
	for (int radius = 0; radius < 8; radius++) {
		canvas.FillCircle(GFX::point(7, 7), radius, white);
		const int filled = Drawn(target).count;
		canvas.StrokeCircle(GFX::point(7, 7), radius, white);
		const Drawn both = drawn();
		CHECK(both.count == filled && both.left == 7 - radius && both.right == 8 + radius
			&& both.top == 7 - radius && both.bottom == 8 + radius,
			"%d bit: the circle of radius %d", depth, radius);
	}
	target->Release();
}


// Every shape, moved by the origin and cut by the clipping, is what the whole
// one is there, and nothing is drawn elsewhere
static void
TestShapesOriginAndClip()
{
	const uint32 ink = 0x123456;
	const Pattern half = Pattern::Dither();
	const Polygon polygon = NewPolygon();
	const struct {
		const char* name;
		std::function<void(Canvas&)> draw;
	} shapes[] = {
		{ "PutPixel()", [&](Canvas& c) { c.PutPixel(GFX::point(6, 6), ink); } },
		{ "StrokeLine()", [&](Canvas& c) { c.StrokeLine(GFX::point(1, 3), GFX::point(14, 9), ink); } },
		{ "StrokeRect()", [&](Canvas& c) { c.StrokeRect(GFX::rect(1, 2, 12, 11), ink); } },
		{ "FillRect()", [&](Canvas& c) { c.FillRect(GFX::rect(1, 2, 12, 11), ink); } },
		{ "FillRect(), pattern", [&](Canvas& c) { c.FillRect(GFX::rect(1, 2, 12, 11), ink, half); } },
		{ "StrokeCircle()", [&](Canvas& c) { c.StrokeCircle(GFX::point(7, 7), 6, ink); } },
		{ "FillCircle()", [&](Canvas& c) { c.FillCircle(GFX::point(7, 7), 6, ink); } },
		{ "FillCircle(), pattern", [&](Canvas& c) { c.FillCircle(GFX::point(7, 7), 6, ink, half); } },
		{ "StrokePolygon()", [&](Canvas& c) { c.StrokePolygon(polygon, ink); } },
		{ "FillPolygon()", [&](Canvas& c) { c.FillPolygon(polygon, ink); } },
		{ "FillPolygon(), pattern", [&](Canvas& c) { c.FillPolygon(polygon, ink, half); } },
	};
	Bitmap* whole = NewBitmap(kSize, kSize, 32);
	Bitmap* moved = NewBitmap(kSize, kSize, 32);
	for (const auto& shape : shapes) {
		Canvas(whole).Clear(0);
		Canvas wholeCanvas(whole);
		shape.draw(wholeCanvas);
		CHECK(Drawn(whole).count > 0, "%s drew nothing", shape.name);

		// (by even numbers, for the pattern stays with the bitmap)
		for (int offset = -20; offset <= 20; offset += 2) {
			Canvas(moved).Clear(0);
			Canvas canvas(moved);
			const GFX::rect clip(3, 4, 9, 7);
			canvas.SetClipping(clip);
			canvas.SetOrigin(GFX::point(offset, -offset));
			shape.draw(canvas);
			bool same = true;
			for (int y = 0; y < kSize; y++) {
				for (int x = 0; x < kSize; x++) {
					const int fromX = x - offset, fromY = y + offset;
					const bool inside = x >= 3 && x < 12 && y >= 4 && y < 11
						&& fromX >= 0 && fromX < kSize && fromY >= 0 && fromY < kSize;
					same = same && moved->GetPixel(x, y)
						== (inside ? whole->GetPixel(fromX, fromY) : 0);
				}
			}
			CHECK(same, "%s with the origin at %d,%d and a clipping", shape.name, offset, -offset);
		}
	}

	// Coordinates that don't fit in 16 bits together
	Canvas(moved).Clear(0);
	Canvas canvas(moved);
	canvas.SetOrigin(GFX::point(32767, 32767));
	for (const auto& shape : shapes)
		shape.draw(canvas);
	canvas.FillRect(GFX::rect(32767, 32767, 20, 20), ink, half);
	CHECK(Drawn(moved).count == 0, "the coordinates of the shapes went around");

	whole->Release();
	moved->Release();
}


// A bitmap with a transparent colour is kept packed once it has been blitted,
// and has to be unpacked to be drawn on
static void
TestPutPixelAfterBlit()
{
	Bitmap* sprite = NewBitmap(8, 8, 32);
	sprite->SetColorKey((uint32)0);
	Bitmap* target = NewBitmap(kSize, kSize, 32);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	Canvas(sprite).PutPixel(GFX::point(3, 2), 0x123456);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	CHECK(Drawn(target).Is(3, 2, 4, 3) && target->GetPixel(3, 2) == 0x123456,
		"PutPixel() on a bitmap that was blitted");
	target->Release();
	sprite->Release();
}


static void
TestPattern()
{
	CHECK(Pattern().IsSolid() && Pattern::Dither(Pattern::kDitherLevels).IsSolid(),
		"a solid pattern");
	CHECK(!Pattern::Dither(15).IsSolid(), "15 pixels out of 16 are not all");
	bool grows = true;
	for (int level = 0; level <= Pattern::kDitherLevels; level++) {
		const Pattern pattern = Pattern::Dither(level);
		int count = 0;
		for (int y = 0; y < 8; y++) {
			for (int x = 0; x < 8; x++) {
				count += pattern.IsSet(x, y) ? 1 : 0;
				grows = grows && (pattern.IsSet(x, y) || !Pattern::Dither(level - 1).IsSet(x, y));
			}
		}
		CHECK(count == level * 4, "level %d has %d pixels of 64", level, count);
	}
	CHECK(grows, "a higher level lost pixels of a lower one");

	// The highest bit is on the left, the first row at the top; it goes on
	// every 8 pixels
	const uint8 rows[8] = { 0x80, 0, 0, 0x01, 0, 0, 0, 0 };
	Bitmap* target = NewBitmap(kSize, kSize, 32);
	Canvas(target).FillRect(GFX::rect(0, 0, kSize, kSize), 1, Pattern(rows));
	CHECK(Drawn(target).count == 8 && target->GetPixel(0, 0) == 1 && target->GetPixel(8, 8) == 1
		&& target->GetPixel(7, 3) == 1 && target->GetPixel(15, 11) == 1, "a pattern of one's own");
	target->Release();
}


// A colour or its number are the same key, and it can be taken away
static void
TestColorKey(int depth)
{
	Bitmap* sprite = NewBitmap(4, 4, depth);
	Canvas(sprite).Clear(GFX::Color(200, 200, 200));
	Bitmap* target = NewBitmap(4, 4, 32);

	uint32 key = 0;
	CHECK(!sprite->GetColorKey(key), "%d bits, a key nobody set", depth);
	sprite->SetColorKey(GFX::Color(200, 200, 200));
	CHECK(sprite->GetColorKey(key) && key == sprite->GetPixel(0, 0), "%d bits, key %u",
		depth, key);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	CHECK(Drawn(target).count == 0, "%d bits, the key was drawn", depth);

	sprite->ClearColorKey();
	CHECK(!sprite->GetColorKey(key), "%d bits, the key is still there", depth);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	CHECK(Drawn(target).count == 16, "%d bits, not drawn without a key", depth);

	sprite->Release();
	target->Release();
}


// 255 must bring back the bitmap as it was, whatever its depth
static void
TestAlpha(int depth)
{
	Bitmap* sprite = NewBitmap(4, 4, depth);
	Canvas(sprite).Clear(sprite->MapRGBColor(200, 200, 200));
	Bitmap* target = NewBitmap(4, 4, 32);
	Canvas canvas(target);

	canvas.Blit(sprite, GFX::point(0, 0));
	const uint32 opaque = target->GetPixel(0, 0);
	canvas.Clear();
	sprite->SetAlpha(127);
	canvas.Blit(sprite, GFX::point(0, 0));
	const int half = target->GetPixel(0, 0) & 0xff;
	CHECK(half > 90 && half < 110, "%d bits, half opaque: %d", depth, half);

	canvas.Clear();
	sprite->SetAlpha(255);
	CHECK(canvas.Blit(sprite, GFX::point(0, 0)) && target->GetPixel(0, 0) == opaque,
		"%d bits, opaque again", depth);
	canvas.Clear();
	CHECK(canvas.BlitScaled(sprite, GFX::rect(0, 0, 2, 2)) && target->GetPixel(0, 0) == opaque,
		"%d bits, opaque and scaled", depth);

	sprite->Release();
	target->Release();
}


// The alpha of the single pixels outlives SetAlpha(255)
static void
TestPixelAlpha()
{
	SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, 4, 4, 32,
		SDL_PIXELFORMAT_ARGB8888);
	SDL_FillRect(surface, nullptr, SDL_MapRGBA(surface->format, 200, 200, 200, 0));
	uint8 file[1024];
	SDL_RWops* memory = SDL_RWFromMem(file, sizeof(file));
	SDL_SaveBMP_RW(surface, memory, 0);
	const size_t size = SDL_RWtell(memory);
	SDL_RWclose(memory);
	SDL_FreeSurface(surface);

	Bitmap* sprite = Bitmap::Load(file, size);
	Bitmap* target = NewBitmap(4, 4, 32);
	sprite->SetAlpha(127);
	sprite->SetAlpha(255);
	Canvas(target).Blit(sprite, GFX::point(0, 0));
	CHECK(Drawn(target).count == 0, "a transparent pixel was drawn");
	sprite->Release();
	target->Release();
}


int
main()
{
	SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);

	TestOriginAndClip();
	const int depths[] = { 8, 16, 24, 32 };
	const bool keyToIndexed = KeyToIndexedWorks();
	if (!keyToIndexed)
		std::printf("SKIP: this SDL can't blit a colour key to 8 bits\n");
	for (int depth : depths) {
		TestShapes(depth);
		TestColorKey(depth);
		TestAlpha(depth);
		for (int targetDepth : depths)
			if (keyToIndexed || depth == 8 || targetDepth != 8)
				TestScaled(depth, targetDepth);
	}
	TestScaledClip();
	TestIndexed();
	TestMasked();
	TestShapesOriginAndClip();
	TestPutPixelAfterBlit();
	TestPattern();
	TestPixelAlpha();
	TestEngineClipping();

	if (sFailures == 0)
		std::printf("CanvasTest: all good\n");
	return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
