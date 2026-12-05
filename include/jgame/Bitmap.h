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
	void PutPixel(int32 x, int32 y, const uint32 color);
	void StrokeLine(int32 xStart, int32 yStart,
			int32 xEnd, int32 yEnd, const uint32 color);
	void StrokeRect(const GFX::rect& rect, const uint32 color);
	void StrokePolygon(const Polygon& polygon, const uint32 color);
	void StrokePolygon(const Polygon& polygon, const uint32 color,
				int32 xOffset, int32 yOffset);

	void FillRect(const GFX::rect& rect, const uint32 color);
	// Paints only some of the rect's pixels, in a regular pattern (an ordered
	// dither): `level` of every kDitherLevels, so 0 paints nothing, half of
	// them is a chequerboard and kDitherLevels is a plain FillRect(). It
	// darkens or tints what is there without blending. The pattern follows
	// the bitmap, not the rect, so rects next to each other fit together.
	static const uint8 kDitherLevels = 16;
	void FillRectDithered(const GFX::rect& rect, const uint32 color, uint8 level);
	void FillPolygon(const Polygon& polygon, const uint32 color);
	void FillPolygon(const Polygon& polygon, const uint32 color,
					int32 xOffset, int32 yOffset);

	void StrokeCircle(const int16& centerX, const int16& centerY,
					const uint32 radius, const uint32 color);
	void FillCircle(const int16& centerX, const int16& centerY,
					const uint32 radius, const uint32 color);

	// Blitting
	void BlitTo(Bitmap* target, const GFX::point& where) const;

	void GetRGBColor(uint32 color, uint8& r, uint8& g, uint8& b);
	uint32 MapRGBColor(const uint8 r, const uint8 g, const uint8 b);

	// Flip / Mirror
	// A mirrored copy, made the first time and then kept. It belongs to this
	// bitmap: Acquire() it to keep it longer. After changing this bitmap
	// (pixels, palette, color key...) call InvalidateMirror(): the next
	// GetMirrored() makes the copy again, in the same Bitmap object (its
	// Pixels() may move).
	Bitmap* GetMirrored() const;
	void InvalidateMirror();
	// Mirrors the bitmap itself, and moves its position left by its width
	// (not below 0)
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
	friend class GraphicsEngine;

	SDL_Surface* fSurface;
	Bitmap* fMirrored;
	bool fMirrorStale;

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
