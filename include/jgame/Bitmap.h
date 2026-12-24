/*
 * Bitmap.h
 *
 *  Created on: 29/mag/2012
 *      Author: Stefano Ceccherini
 *
 * A picture in memory: its pixels, its palette if it has 8 bits per pixel, and
 * what of it is transparent. To draw on it make a Canvas (see Canvas.h).
 *
 * Bitmaps are reference counted. A new one (also from Load() and Clone()) has
 * one reference, its maker's, to give back with Release():
 *
 *   Bitmap* bitmap = new Bitmap(16, 16, 32);
 *   ...
 *   bitmap->Release();
 */

#pragma once

#include <jgame/Referenceable.h>
#include <jgame/GraphicsDefs.h>
#include <jgame/SupportDefs.h>

struct SDL_Surface;

namespace jgame {

class GraphicsEngine;
class Polygon;
class Bitmap : public AutoDeletingReferenceable {
public:
	// 8, 16, 24 or 32 bits per pixel. Throws std::runtime_error if it can't be made.
	Bitmap(uint16 width, uint16 height, uint16 bitsPerPixel);
	// Copies pixels that are ready in memory: `height` rows of `width` pixels, one
	// after the other, of the bitmap's depth. What doesn't fit is left out.
	void ImportData(const void *data, uint32 width, uint32 height);

	// For reading or writing the pixels directly, between Lock() and Unlock():
	// Height() rows, Pitch() bytes from each other
	bool Lock() const;
	void Unlock() const;

	void* Pixels() const;
	// In the bitmap's format. The point must be inside the bitmap: it isn't checked.
	uint32 GetPixel(uint16 x, uint16 y) const;

	// The position (see SetPosition()) and the size
	GFX::rect Frame() const;
	uint16 Width() const;
	uint16 Height() const;
	uint16 Pitch() const;
	uint16 BitsPerPixel() const;

	// A point kept with the bitmap for whoever wants it, e.g. where the picture is
	// held when it is drawn: drawing doesn't look at it
	void SetPosition(uint16 x, uint16 y);

	// Paints it all, in a colour in the bitmap's format
	void Clear(uint32 color = 0);

	// The palette, of an 8 bit bitmap: `num` colours from the number `start`, or
	// all of them
	void SetColors(const GFX::Color* colors, uint8 start, int num);
	void SetColors(const GFX::Color& color, uint8 start, int num);
	void GetPalette(GFX::Palette& palette) const;
	void SetPalette(const GFX::Palette& palette);

	// What is transparent when the bitmap is blitted: the pixels of one colour
	// (in an 8 bit bitmap a number is the index in the palette). GetColorKey() is
	// false if there is none.
	bool GetColorKey(uint32& colorKey) const;
	void SetColorKey(uint32 key, bool on = true);
	void SetColorKey(uint8 r, uint8 g, uint8 b, bool on = true);
	void ClearColorKey() { SetColorKey(0, false); };
	// How opaque all of it is, from 0 to 254 (255 is taken as 254). With `on`
	// false a bitmap that was see-through stays so.
	void SetAlpha(uint8 alphaValue, bool on = true);

	// The old way to draw, to be taken away: Canvas has the same methods, that
	// follow its origin and its clipping. Two have another size there:
	// StrokeRect() is a pixel smaller, as big as FillRect(), and FillCircle() a
	// pixel larger, as big as StrokeCircle().
	[[deprecated("use Canvas::PutPixel()")]]
	void PutPixel(int32 x, int32 y, const uint32 color);
	[[deprecated("use Canvas::StrokeLine()")]]
	void StrokeLine(int32 xStart, int32 yStart,
			int32 xEnd, int32 yEnd, const uint32 color);
	[[deprecated("use Canvas::StrokeRect()")]]
	void StrokeRect(const GFX::rect& rect, const uint32 color);
	[[deprecated("use Canvas::StrokePolygon()")]]
	void StrokePolygon(const Polygon& polygon, const uint32 color);
	[[deprecated("use Canvas::StrokePolygon()")]]
	void StrokePolygon(const Polygon& polygon, const uint32 color,
				int32 xOffset, int32 yOffset);

	[[deprecated("use Canvas::FillRect()")]]
	void FillRect(const GFX::rect& rect, const uint32 color);
	// Paints only some of the rect's pixels, in a regular pattern (an ordered
	// dither): `level` of every kDitherLevels, so 0 paints nothing, half of
	// them is a chequerboard and kDitherLevels is a plain FillRect(). It
	// darkens or tints what is there without blending. The pattern follows
	// the bitmap, not the rect, so rects next to each other fit together.
	static const uint8 kDitherLevels = 16;
	[[deprecated("use Canvas::FillRect() with a Pattern")]]
	void FillRectDithered(const GFX::rect& rect, const uint32 color, uint8 level);
	[[deprecated("use Canvas::FillPolygon()")]]
	void FillPolygon(const Polygon& polygon, const uint32 color);
	[[deprecated("use Canvas::FillPolygon()")]]
	void FillPolygon(const Polygon& polygon, const uint32 color,
					int32 xOffset, int32 yOffset);

	[[deprecated("use Canvas::StrokeCircle()")]]
	void StrokeCircle(const int16& centerX, const int16& centerY,
					const uint32 radius, const uint32 color);
	[[deprecated("use Canvas::FillCircle()")]]
	void FillCircle(const int16& centerX, const int16& centerY,
					const uint32 radius, const uint32 color);

	[[deprecated("use Canvas::Blit()")]]
	void BlitTo(Bitmap* target, const GFX::point& where) const;

	// From a colour in the bitmap's format to its components, and back (in an 8 bit
	// bitmap, to the nearest colour of the palette)
	void GetRGBColor(uint32 color, uint8& r, uint8& g, uint8& b);
	uint32 MapRGBColor(const uint8 r, const uint8 g, const uint8 b);

	// Left to right. Mirrors the bitmap itself, and moves its position left by its width
	// (not below 0). To keep the original, mirror a Clone().
	void Mirror();
	// Upside down, the bitmap itself
	void Flip();

	// A copy, with its own pixels
	Bitmap* Clone() const;

	// From a BMP, in a file or in memory. Null if it can't be read.
	static Bitmap* Load(const char* fileName);
	static Bitmap* Load(const void* data, const size_t size);

	// As a BMP; false if the file can't be written
	bool Save(const char* fileName) const;
	void Dump() const;

protected:
	friend class Canvas;
	friend class GraphicsEngine;

	SDL_Surface* fSurface;

	GFX::point fOffset;

	bool fOwnsSurface;

	Bitmap(SDL_Surface* surface, bool ownsSurface = true);
	virtual ~Bitmap();

	SDL_Surface* Surface() const;
};


// A bitmap on pixels that are in memory already, without copying them: rows of
// `width` pixels one after the other, `depth` bits each. They must last as long as
// the bitmap, which frees them with delete[] if `ownsData`.
class DataBitmap : public Bitmap {
public:
	DataBitmap(void* data, uint16 width, uint16 height, uint16 depth, bool ownsData);
	virtual ~DataBitmap();
private:
	uint8* fData;
	bool fOwns;
};

} // namespace jgame
