/*
 * Canvas.h
 *
 * Draws on a Bitmap: the screen or any other.
 *
 *   Canvas canvas(gfx->ScreenBitmap());
 *   canvas.SetOrigin(window.LeftTop());
 *   canvas.Blit(icon, GFX::point(4, 4));
 *
 * Make one when you need to draw, don't keep it: SetVideoMode() replaces the
 * screen bitmap.
 *
 * Colours are a GFX::Color, or a number in the bitmap's format (see
 * Bitmap::MapRGBColor()): for 8 bit bitmaps, the index in the palette.
 */
#pragma once

#include <jgame/GraphicsDefs.h>
#include <jgame/Pattern.h>
#include <jgame/SupportDefs.h>

namespace jgame {

class Bitmap;
class Font;
class Polygon;

class Canvas {
public:
	explicit Canvas(Bitmap* target);
	~Canvas();

	Canvas(const Canvas&) = delete;
	Canvas& operator=(const Canvas&) = delete;

	Bitmap* Target() const;

	// Moves (0, 0) to this point of the bitmap
	void SetOrigin(const GFX::point& origin);
	GFX::point Origin() const;

	// Draws only inside `rect`, which is relative to the current origin
	void SetClipping(const GFX::rect& rect);
	void ClearClipping();

	// Draws `source`, or a part of it, in its own size. Between 8 bit bitmaps the
	// palettes should be the same, or the colours are matched to the nearest.
	// The blits return false if they fail.
	bool Blit(const Bitmap* source, const GFX::point& where);
	bool Blit(const Bitmap* source, const GFX::rect& sourceRect,
		const GFX::point& where);

	// Stretches `source`, or a part of it, to fill `destRect`. If you draw it in
	// every frame, keep a scaled bitmap instead: it is faster.
	bool BlitScaled(const Bitmap* source, const GFX::rect& destRect);
	bool BlitScaled(const Bitmap* source, const GFX::rect& sourceRect,
		const GFX::rect& destRect);

	// Draws `source` through an 8 bit `mask` (see GraphicsEngine::MASK_VALUES),
	// starting from `maskOrigin` in the mask
	bool BlitMasked(const Bitmap* source, const GFX::point& where,
		const Bitmap* mask, const GFX::point& maskOrigin);

	void Clear(uint32 color = 0);
	void Clear(const GFX::Color& color);

	// To copy a whole image use Bitmap::ImportData(), it is faster
	void PutPixel(const GFX::point& where, uint32 color);
	void PutPixel(const GFX::point& where, const GFX::Color& color);

	void StrokeLine(const GFX::point& from, const GFX::point& to, uint32 color);
	void StrokeLine(const GFX::point& from, const GFX::point& to,
		const GFX::Color& color);

	void StrokeRect(const GFX::rect& rect, uint32 color);
	void StrokeRect(const GFX::rect& rect, const GFX::Color& color);
	void FillRect(const GFX::rect& rect, uint32 color,
		const Pattern& pattern = Pattern());
	void FillRect(const GFX::rect& rect, const GFX::Color& color,
		const Pattern& pattern = Pattern());

	void StrokeCircle(const GFX::point& center, uint16 radius, uint32 color);
	void StrokeCircle(const GFX::point& center, uint16 radius,
		const GFX::Color& color);
	void FillCircle(const GFX::point& center, uint16 radius, uint32 color,
		const Pattern& pattern = Pattern());
	void FillCircle(const GFX::point& center, uint16 radius,
		const GFX::Color& color, const Pattern& pattern = Pattern());

	// The polygon needs at least three points. FillPolygon() leaves out the top and
	// the bottom row: stroke it too if you need them.
	void StrokePolygon(const Polygon& polygon, uint32 color);
	void StrokePolygon(const Polygon& polygon, const GFX::Color& color);
	void FillPolygon(const Polygon& polygon, uint32 color,
		const Pattern& pattern = Pattern());
	void FillPolygon(const Polygon& polygon, const GFX::Color& color,
		const Pattern& pattern = Pattern());

private:
	friend class Font;
	class ClipSetter;
	class Painter;

	uint32 _MapColor(const GFX::Color& color) const;
	// For the fonts that only draw on a Bitmap: goes away with Font's old methods
	void _DrawOldGlyph(const Font& font, int x, int y, uint8 ch, uint32 color,
		int scale);

	Bitmap* fTarget;
	GFX::point fOrigin;

	// In the bitmap's coordinates. They are not a GFX::rect because the sum with
	// the origin may not fit in its 16 bits.
	bool fHasClip;
	int32 fClipX;
	int32 fClipY;
	int32 fClipW;
	int32 fClipH;
};

} // namespace jgame
