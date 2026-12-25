/*
 * Bitmap.h
 *
 *  Created on: 29/mag/2012
 *      Author: Stefano Ceccherini
 *
 * An image in memory. To draw on it, use a Canvas.
 *
 * Bitmaps are reference counted: call Release() when you are done with one you
 * made with new, Load() or Clone().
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
	// 8, 16, 24 or 32 bits per pixel. Throws std::runtime_error if it fails.
	Bitmap(uint16 width, uint16 height, uint16 bitsPerPixel);
	// Copies `width` x `height` pixels, in the bitmap's format
	void ImportData(const void *data, uint32 width, uint32 height);

	// Call Lock() before using Pixels(), and Unlock() after. Each row is Pitch()
	// bytes long.
	bool Lock() const;
	void Unlock() const;

	void* Pixels() const;
	// (x, y) must be inside the bitmap
	uint32 GetPixel(uint16 x, uint16 y) const;

	GFX::rect Frame() const;
	uint16 Width() const;
	uint16 Height() const;
	uint16 Pitch() const;
	uint16 BitsPerPixel() const;

	// A point the game can use as it likes. It doesn't affect drawing.
	void SetPosition(uint16 x, uint16 y);

	// The palette, for 8 bit bitmaps
	void SetColors(const GFX::Color* colors, uint8 start, int num);
	void SetColors(const GFX::Color& color, uint8 start, int num);
	void GetPalette(GFX::Palette& palette) const;
	void SetPalette(const GFX::Palette& palette);

	// The colour that is transparent when the bitmap is drawn
	bool GetColorKey(uint32& colorKey) const;
	void SetColorKey(uint32 key);
	void SetColorKey(const GFX::Color& color);
	void ClearColorKey();
	[[deprecated("use the one without `on`, or ClearColorKey()")]]
	void SetColorKey(uint32 key, bool on);
	[[deprecated("use the one with a GFX::Color")]]
	void SetColorKey(uint8 r, uint8 g, uint8 b, bool on = true);
	// The opacity, from 0 to 255 (opaque)
	void SetAlpha(uint8 value);
	[[deprecated("use the one without `on`: 255 is opaque")]]
	void SetAlpha(uint8 value, bool on);

	// Deprecated: use Canvas. See MIGRATING.md.
	[[deprecated("use Canvas::Clear()")]]
	void Clear(uint32 color = 0);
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

	// Convert a colour from the bitmap's format, and to it
	void GetRGBColor(uint32 color, uint8& r, uint8& g, uint8& b);
	uint32 MapRGBColor(const uint8 r, const uint8 g, const uint8 b);

	// Flips the bitmap left to right, and moves its position left by its width
	void Mirror();
	// Flips the bitmap upside down
	void Flip();

	Bitmap* Clone() const;

	// Loads a BMP. Returns null if it can't.
	static Bitmap* Load(const char* fileName);
	static Bitmap* Load(const void* data, const size_t size);

	// Saves as a BMP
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


// A bitmap that uses existing pixels, without copying them. If `ownsData` is true
// it frees them with delete[].
class DataBitmap : public Bitmap {
public:
	DataBitmap(void* data, uint16 width, uint16 height, uint16 depth, bool ownsData);
	virtual ~DataBitmap();
private:
	uint8* fData;
	bool fOwns;
};

} // namespace jgame
