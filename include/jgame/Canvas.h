/*
 * Canvas.h
 *
 * Everything that is drawn is drawn with a Canvas, on a Bitmap: the screen
 * (GraphicsEngine::ScreenBitmap()) or any other. It is a small object, to make
 * where the drawing is done and to throw away after:
 *
 *   Canvas canvas(gfx->ScreenBitmap());
 *   canvas.SetOrigin(window.LeftTop());
 *   canvas.SetClipping(GFX::rect(0, 0, window.w, window.h));
 *   canvas.FillRect(GFX::rect(0, 0, window.w, window.h), GFX::Color(40, 40, 60));
 *   canvas.Blit(icon, GFX::point(4, 4));
 *   font.DrawText(canvas, 24, 4, "Inventory", white);
 *
 * Don't keep one for the screen across GraphicsEngine::SetVideoMode(), which
 * makes a new screen bitmap: it would go on drawing on the old one.
 *
 * Origin and clipping: they belong to the canvas, not to the bitmap. They end
 * with it, and two canvases on the same bitmap don't disturb each other.
 *
 * Points and rects: a point says where to draw, a rect how big too. So Blit()
 * takes a point and never scales, BlitScaled() takes a rect. The rects passed
 * are never changed. The same rect or circle covers the same area whether it is
 * filled or stroked.
 *
 * Colours: a GFX::Color (its alpha doesn't count), or a number in the bitmap's
 * format, which is what Bitmap::MapRGBColor() gives or, in an 8 bit bitmap, the
 * index in the palette. The number is quicker if the same colour is used many
 * times.
 *
 * Transparency: the blits leave out what is transparent in the source, see
 * Bitmap::SetColorKey() and SetAlpha().
 *
 * 8 bit bitmaps: from one to another the pixels are copied as they are only if
 * the two palettes are the same. Otherwise each pixel becomes the nearest colour
 * in the palette of the target.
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
	// The canvas keeps a reference to `target`, which can't be null
	explicit Canvas(Bitmap* target);
	~Canvas();

	Canvas(const Canvas&) = delete;
	Canvas& operator=(const Canvas&) = delete;

	Bitmap* Target() const;

	// The point of the bitmap that is (0, 0) for the canvas, in the bitmap's
	// coordinates (whatever the origin was)
	void SetOrigin(const GFX::point& origin);
	GFX::point Origin() const;

	// Nothing is drawn out of `rect`, which is relative to the origin there is
	// now: moving the origin afterwards doesn't move the clipping. It
	// replaces the clipping there was. The one of the bitmap
	// (GraphicsEngine::SetClipping()) holds as well.
	void SetClipping(const GFX::rect& rect);
	void ClearClipping();

	// The blits return false if the drawing failed. Drawing nothing, because it
	// is all out of the clipping, is not a failure.

	// `source`, or the part of it in `sourceRect`, with its left top corner in
	// `where`, as big as it is
	bool Blit(const Bitmap* source, const GFX::point& where);
	bool Blit(const Bitmap* source, const GFX::rect& sourceRect,
		const GFX::point& where);

	// The same, stretched to fill `destRect` (without smoothing). `sourceRect`
	// must be all inside `source`. It makes a stretched copy each time: for what
	// is drawn in every frame it is better to keep one.
	bool BlitScaled(const Bitmap* source, const GFX::rect& destRect);
	bool BlitScaled(const Bitmap* source, const GFX::rect& sourceRect,
		const GFX::rect& destRect);

	// `source` where `mask`, an 8 bit bitmap, lets it through: see
	// GraphicsEngine::MASK_VALUES. `maskOrigin` is the point of the mask that
	// goes with the left top corner of `source`. Out of the mask nothing is
	// drawn.
	bool BlitMasked(const Bitmap* source, const GFX::point& where,
		const Bitmap* mask, const GFX::point& maskOrigin);

	// Paints it all, inside the clipping
	void Clear(uint32 color = 0);
	void Clear(const GFX::Color& color);

	// (If the pixels of a picture are ready in memory, Bitmap::ImportData() is
	// much quicker)
	void PutPixel(const GFX::point& where, uint32 color);
	void PutPixel(const GFX::point& where, const GFX::Color& color);

	// Both ends are drawn
	void StrokeLine(const GFX::point& from, const GFX::point& to, uint32 color);
	void StrokeLine(const GFX::point& from, const GFX::point& to,
		const GFX::Color& color);

	// The outline is inside the rect: its outermost pixels
	void StrokeRect(const GFX::rect& rect, uint32 color);
	void StrokeRect(const GFX::rect& rect, const GFX::Color& color);
	void FillRect(const GFX::rect& rect, uint32 color,
		const Pattern& pattern = Pattern());
	void FillRect(const GFX::rect& rect, const GFX::Color& color,
		const Pattern& pattern = Pattern());

	// `radius` pixels on each side of the centre: 0 is a dot
	void StrokeCircle(const GFX::point& center, uint16 radius, uint32 color);
	void StrokeCircle(const GFX::point& center, uint16 radius,
		const GFX::Color& color);
	void FillCircle(const GFX::point& center, uint16 radius, uint32 color,
		const Pattern& pattern = Pattern());
	void FillCircle(const GFX::point& center, uint16 radius,
		const GFX::Color& color, const Pattern& pattern = Pattern());

	// Polygons of less than three points are not drawn. FillPolygon() paints the
	// inside, without the top and the bottom row of the outline.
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
