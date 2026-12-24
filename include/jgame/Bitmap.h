/*
 * Bitmap.h
 *
 *  Created on: 29/mag/2012
 *      Author: Stefano Ceccherini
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
	Bitmap(uint16 width, uint16 height, uint16 bytesPerPixel);
	// Copies pixels that are ready in memory: `height` rows of `width` pixels, one
	// after the other, of the bitmap's depth. What doesn't fit is left out.
	void ImportData(const void *data, uint32 width, uint32 height);

	// Locking
	bool Lock() const;
	void Unlock() const;

	void* Pixels() const;
	uint32 GetPixel(uint16 x, uint16 y) const;

	// Attributes
	GFX::rect Frame() const;
	uint16 Width() const;
	uint16 Height() const;
	uint16 Pitch() const;
	uint16 BitsPerPixel() const;

	void SetPosition(uint16 x, uint16 y);

	void Clear(uint32 color = 0);

	// Colors and palette
	void SetColors(const GFX::Color* colors, uint8 start, int num);
	void SetColors(const GFX::Color& color, uint8 start, int num);
	void GetPalette(GFX::Palette& palette) const;
	void SetPalette(const GFX::Palette& palette);

	bool GetColorKey(uint32& colorKey) const;
	void SetColorKey(uint32 key, bool on = true);
	void SetColorKey(uint8 r, uint8 g, uint8 b, bool on = true);
	void ClearColorKey() { SetColorKey(0, false); };
	void SetAlpha(uint8 alphaValue, bool on = true);

	// Drawing
	// The old methods, to be taken away: Canvas has the same ones,
	// that follow its origin and its clipping. (There, StrokeRect() and
	// FillCircle() are not as big as these: the first is a pixel smaller, as big
	// as FillRect(), and the second goes a pixel further, up to StrokeCircle())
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

	// Blitting
	[[deprecated("use Canvas::Blit()")]]
	void BlitTo(Bitmap* target, const GFX::point& where) const;

	void GetRGBColor(uint32 color, uint8& r, uint8& g, uint8& b);
	uint32 MapRGBColor(const uint8 r, const uint8 g, const uint8 b);

	// Flip / Mirror
	// Mirrors the bitmap itself, and moves its position left by its width
	// (not below 0). To keep the original, mirror a Clone().
	void Mirror();
	void Flip();

	Bitmap* Clone() const;

	// Load / Save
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


class DataBitmap : public Bitmap {
public:
	DataBitmap(void* data, uint16 width, uint16 height, uint16 depth, bool ownsData);
	virtual ~DataBitmap();
private:
	uint8* fData;
	bool fOwns;
};

} // namespace jgame
