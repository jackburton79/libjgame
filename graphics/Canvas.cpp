/*
 * Canvas.cpp
 */

#include <jgame/Canvas.h>

#include <jgame/Bitmap.h>
#include <jgame/Font.h>
#include <jgame/GraphicsEngine.h>
#include <jgame/Polygon.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

#include <SDL.h>

namespace jgame {


// Puts the canvas' clipping on the target's surface, inside the one the surface
// has, and gives the surface its own back at the end
class Canvas::ClipSetter {
public:
	explicit ClipSetter(const Canvas& canvas)
		:
		fSurface(canvas.fTarget->Surface())
	{
		SDL_GetClipRect(fSurface, &fPrevious);
		fVisible = fPrevious;
		if (canvas.fHasClip) {
			const SDL_Rect clip = { canvas.fClipX, canvas.fClipY,
				canvas.fClipW, canvas.fClipH };
			if (!SDL_IntersectRect(&fPrevious, &clip, &fVisible))
				fVisible.w = fVisible.h = 0;
			SDL_SetClipRect(fSurface, &fVisible);
		}
	}

	~ClipSetter()
	{
		SDL_SetClipRect(fSurface, &fPrevious);
	}

	ClipSetter(const ClipSetter&) = delete;
	ClipSetter& operator=(const ClipSetter&) = delete;

	// The part of the surface that can be drawn on
	const SDL_Rect& Visible() const { return fVisible; }

private:
	SDL_Surface* fSurface;
	SDL_Rect fPrevious;
	SDL_Rect fVisible;
};


static inline void
WritePixel(uint8* pixel, int bytesPerPixel, uint32 color)
{
	switch (bytesPerPixel) {
		case 1:
			*pixel = (uint8)color;
			break;
		case 2:
		{
			const uint16 color16 = (uint16)color;
			std::memcpy(pixel, &color16, sizeof(color16));
			break;
		}
		case 4:
			std::memcpy(pixel, &color, sizeof(color));
			break;
		default:
			// 24 bit: the three bytes that Bitmap::GetPixel() reads
			if (SDL_BYTEORDER == SDL_BIG_ENDIAN) {
				pixel[0] = (uint8)(color >> 16);
				pixel[1] = (uint8)(color >> 8);
				pixel[2] = (uint8)color;
			} else {
				pixel[0] = (uint8)color;
				pixel[1] = (uint8)(color >> 8);
				pixel[2] = (uint8)(color >> 16);
			}
			break;
	}
}


// Writes the pixels of the shapes, in the bitmap's coordinates, where the
// clipping and the pattern let it. The surface is locked meanwhile.
class Canvas::Painter {
public:
	Painter(const Canvas& canvas, uint32 color, const Pattern& pattern = Pattern())
		:
		fClip(canvas),
		fSurface(canvas.fTarget->Surface()),
		fColor(color),
		fPattern(pattern),
		fSolid(pattern.IsSolid())
	{
		fLocked = SDL_LockSurface(fSurface) == 0;
	}

	~Painter()
	{
		if (fLocked)
			SDL_UnlockSurface(fSurface);
	}

	Painter(const Painter&) = delete;
	Painter& operator=(const Painter&) = delete;

	const SDL_Rect& Visible() const { return fClip.Visible(); }

	// The pixels from `left` to `right`, both included
	void Row(int left, int right, int y)
	{
		const SDL_Rect& visible = Visible();
		if (!fLocked || y < visible.y || y >= visible.y + visible.h)
			return;
		left = std::max(left, visible.x);
		right = std::min(right, visible.x + visible.w - 1);
		const int bytesPerPixel = fSurface->format->BytesPerPixel;
		uint8* pixel = reinterpret_cast<uint8*>(fSurface->pixels)
			+ y * fSurface->pitch + left * bytesPerPixel;
		for (int x = left; x <= right; x++, pixel += bytesPerPixel) {
			if (fSolid || fPattern.IsSet(x, y))
				WritePixel(pixel, bytesPerPixel, fColor);
		}
	}

	void Pixel(int x, int y) { Row(x, x, y); }

	void Line(int x1, int y1, int x2, int y2)
	{
		if (y1 == y2) {
			Row(std::min(x1, x2), std::max(x1, x2), y1);
			return;
		}
		const int stepX = x2 < x1 ? -1 : 1;
		const int stepY = y2 < y1 ? -1 : 1;
		const int deltaX = std::abs(x2 - x1);
		const int deltaY = std::abs(y2 - y1);
		if (deltaY < deltaX) {
			int cycle = deltaX >> 1;
			for (; x1 != x2; x1 += stepX) {
				Pixel(x1, y1);
				cycle += deltaY;
				if (cycle > deltaX) {
					cycle -= deltaX;
					y1 += stepY;
				}
			}
		} else {
			int cycle = deltaY >> 1;
			for (; y1 != y2; y1 += stepY) {
				Pixel(x1, y1);
				cycle += deltaX;
				if (cycle > deltaY) {
					cycle -= deltaY;
					x1 += stepX;
				}
			}
		}
		Pixel(x2, y2);
	}

private:
	ClipSetter fClip;
	SDL_Surface* fSurface;
	uint32 fColor;
	Pattern fPattern;
	bool fSolid;
	bool fLocked;
};


// Calls draw(x, y) for each step of an eighth of a circle, centred on (0, 0)
template <typename Draw>
static void
WalkCircle(int radius, Draw draw)
{
	// (signed: y goes below zero when the radius is 0)
	int x = 0;
	int y = radius;
	int decision = 3 - 2 * y;
	while (x <= y) {
		draw(x, y);
		if (decision < 0)
			decision += 4 * x + 6;
		else {
			decision += 4 * (x - y) + 10;
			y--;
		}
		x++;
	}
}


Canvas::Canvas(Bitmap* target)
	:
	fTarget(target),
	fOrigin(GFX::kOrigin),
	fHasClip(false),
	fClipX(0),
	fClipY(0),
	fClipW(0),
	fClipH(0)
{
	fTarget->Acquire();
}


Canvas::~Canvas()
{
	fTarget->Release();
}


Bitmap*
Canvas::Target() const
{
	return fTarget;
}


void
Canvas::SetOrigin(const GFX::point& origin)
{
	fOrigin = origin;
}


GFX::point
Canvas::Origin() const
{
	return fOrigin;
}


void
Canvas::SetClipping(const GFX::rect& rect)
{
	fHasClip = true;
	fClipX = fOrigin.x + rect.x;
	fClipY = fOrigin.y + rect.y;
	fClipW = rect.w;
	fClipH = rect.h;
}


void
Canvas::ClearClipping()
{
	fHasClip = false;
}


bool
Canvas::Blit(const Bitmap* source, const GFX::point& where)
{
	return Blit(source, GFX::rect(0, 0, source->Width(), source->Height()), where);
}


bool
Canvas::Blit(const Bitmap* source, const GFX::rect& sourceRect,
	const GFX::point& where)
{
	ClipSetter clip(*this);
	SDL_Rect from;
	GFXRectToSDLRect(&sourceRect, &from);
	SDL_Rect to = { fOrigin.x + where.x, fOrigin.y + where.y, from.w, from.h };
	return SDL_BlitSurface(source->Surface(), &from, fTarget->Surface(), &to) == 0;
}


bool
Canvas::BlitScaled(const Bitmap* source, const GFX::rect& destRect)
{
	return BlitScaled(source, GFX::rect(0, 0, source->Width(), source->Height()),
		destRect);
}


// SDL_BlitScaled() can't do it with 8 bit surfaces, and SDL_SoftStretch() knows
// nothing of transparency: so the source is stretched as it is into a surface
// like its own, which is then blitted. What is clipped away doesn't change the
// rest either.
bool
Canvas::BlitScaled(const Bitmap* source, const GFX::rect& sourceRect,
	const GFX::rect& destRect)
{
	SDL_Surface* surface = source->Surface();
	if (sourceRect.x < 0 || sourceRect.y < 0 || sourceRect.w == 0 || sourceRect.h == 0
		|| sourceRect.x + sourceRect.w > surface->w
		|| sourceRect.y + sourceRect.h > surface->h)
		return false;

	ClipSetter clip(*this);
	SDL_Rect to = { fOrigin.x + destRect.x, fOrigin.y + destRect.y,
		destRect.w, destRect.h };
	if (!SDL_HasIntersection(&to, &clip.Visible()))
		return true;

	SDL_Surface* stretched = SDL_CreateRGBSurfaceWithFormat(0, to.w, to.h,
		surface->format->BitsPerPixel, surface->format->format);
	if (stretched == nullptr)
		return false;

	SDL_Rect from;
	GFXRectToSDLRect(&sourceRect, &from);
	bool success = SDL_SoftStretch(surface, &from, stretched, nullptr) == 0;
	if (success) {
		if (surface->format->palette != nullptr)
			SDL_SetSurfacePalette(stretched, surface->format->palette);
		Uint32 key;
		if (SDL_GetColorKey(surface, &key) == 0)
			SDL_SetColorKey(stretched, SDL_TRUE, key);
		Uint8 alpha;
		SDL_GetSurfaceAlphaMod(surface, &alpha);
		SDL_SetSurfaceAlphaMod(stretched, alpha);
		SDL_BlendMode blendMode;
		SDL_GetSurfaceBlendMode(surface, &blendMode);
		SDL_SetSurfaceBlendMode(stretched, blendMode);
		success = SDL_BlitSurface(stretched, nullptr, fTarget->Surface(), &to) == 0;
	}
	SDL_FreeSurface(stretched);
	return success;
}


bool
Canvas::BlitMasked(const Bitmap* source, const GFX::point& where,
	const Bitmap* mask, const GFX::point& maskOrigin)
{
	if (mask->BitsPerPixel() != 8)
		return false;

	ClipSetter clip(*this);
	const SDL_Rect& visible = clip.Visible();
	const int destX = fOrigin.x + where.x;
	const int destY = fOrigin.y + where.y;
	// The part of the source that can be seen
	const int left = std::max(0, visible.x - destX);
	const int top = std::max(0, visible.y - destY);
	const int right = std::min<int>(source->Width(), visible.x + visible.w - destX);
	const int bottom = std::min<int>(source->Height(), visible.y + visible.h - destY);
	if (left >= right || top >= bottom)
		return true;

	if (!mask->Lock())
		return false;

	const uint8* const maskBase = reinterpret_cast<const uint8*>(mask->Pixels());
	const int maskPitch = mask->Pitch();
	const int maskWidth = mask->Width();
	const int maskHeight = mask->Height();

	bool success = true;
	for (int y = top; y < bottom; y++) {
		// The mask coordinates can fall outside the mask bitmap, e.g. when an
		// actor is positioned near or beyond the area boundary: whatever is
		// outside counts as fully masked.
		const int maskY = maskOrigin.y + y;
		if (maskY < 0 || maskY >= maskHeight)
			continue;
		const uint8* maskPixels = maskBase + maskY * maskPitch;
		auto valueAt = [&](int x) -> uint8 {
			const int maskX = maskOrigin.x + x;
			return maskX >= 0 && maskX < maskWidth
				? maskPixels[maskX] : (uint8)GraphicsEngine::MASK_COMPLETELY;
		};
		auto isPlain = [&](int x) {
			const uint8 value = valueAt(x);
			return value != GraphicsEngine::MASK_COMPLETELY
				&& value != GraphicsEngine::MASK_SHADE;
		};

		for (int x = left; x < right;) {
			const uint8 value = valueAt(x);
			if (value == GraphicsEngine::MASK_COMPLETELY
				|| (value == GraphicsEngine::MASK_SHADE && (y % 2 != 0 || x % 2 != 0))) {
				x++;
				continue;
			}
			// Pixels that are simply drawn go in one blit per run
			int end = x + 1;
			if (value != GraphicsEngine::MASK_SHADE) {
				while (end < right && isPlain(end))
					end++;
			}
			SDL_Rect from = { x, y, end - x, 1 };
			SDL_Rect to = { destX + x, destY + y, end - x, 1 };
			if (SDL_BlitSurface(source->Surface(), &from, fTarget->Surface(), &to) != 0)
				success = false;
			x = end;
		}
	}
	mask->Unlock();

	return success;
}


uint32
Canvas::_MapColor(const GFX::Color& color) const
{
	return SDL_MapRGB(fTarget->Surface()->format, color.r, color.g, color.b);
}


void
Canvas::Clear(uint32 color)
{
	ClipSetter clip(*this);
	SDL_FillRect(fTarget->Surface(), nullptr, color);
}


void
Canvas::Clear(const GFX::Color& color)
{
	Clear(_MapColor(color));
}


void
Canvas::PutPixel(const GFX::point& where, uint32 color)
{
	// Not with a Painter, which costs more to make than a pixel to write: the two
	// clippings are only looked at
	SDL_Surface* surface = fTarget->Surface();
	const int x = fOrigin.x + where.x;
	const int y = fOrigin.y + where.y;
	const SDL_Rect& clip = surface->clip_rect;
	if (x < clip.x || y < clip.y || x >= clip.x + clip.w || y >= clip.y + clip.h)
		return;
	if (fHasClip && (x < fClipX || y < fClipY || x >= fClipX + fClipW || y >= fClipY + fClipH))
		return;
	if (SDL_MUSTLOCK(surface)) {
		Painter(*this, color).Pixel(x, y);
		return;
	}
	WritePixel(reinterpret_cast<uint8*>(surface->pixels) + y * surface->pitch
		+ x * surface->format->BytesPerPixel, surface->format->BytesPerPixel, color);
}


void
Canvas::PutPixel(const GFX::point& where, const GFX::Color& color)
{
	PutPixel(where, _MapColor(color));
}


void
Canvas::StrokeLine(const GFX::point& from, const GFX::point& to, uint32 color)
{
	Painter(*this, color).Line(fOrigin.x + from.x, fOrigin.y + from.y,
		fOrigin.x + to.x, fOrigin.y + to.y);
}


void
Canvas::StrokeLine(const GFX::point& from, const GFX::point& to, const GFX::Color& color)
{
	StrokeLine(from, to, _MapColor(color));
}


void
Canvas::StrokeRect(const GFX::rect& rect, uint32 color)
{
	if (rect.w == 0 || rect.h == 0)
		return;
	const int left = fOrigin.x + rect.x;
	const int top = fOrigin.y + rect.y;
	const int right = left + rect.w - 1;
	const int bottom = top + rect.h - 1;
	Painter painter(*this, color);
	painter.Row(left, right, top);
	painter.Row(left, right, bottom);
	painter.Line(left, top, left, bottom);
	painter.Line(right, top, right, bottom);
}


void
Canvas::StrokeRect(const GFX::rect& rect, const GFX::Color& color)
{
	StrokeRect(rect, _MapColor(color));
}


void
Canvas::FillRect(const GFX::rect& rect, uint32 color, const Pattern& pattern)
{
	SDL_Rect area = { fOrigin.x + rect.x, fOrigin.y + rect.y, rect.w, rect.h };
	if (pattern.IsSolid()) {
		ClipSetter clip(*this);
		SDL_FillRect(fTarget->Surface(), &area, color);
		return;
	}

	Painter painter(*this, color, pattern);
	if (!SDL_IntersectRect(&area, &painter.Visible(), &area))
		return;
	for (int y = area.y; y < area.y + area.h; y++)
		painter.Row(area.x, area.x + area.w - 1, y);
}


void
Canvas::FillRect(const GFX::rect& rect, const GFX::Color& color,
	const Pattern& pattern)
{
	FillRect(rect, _MapColor(color), pattern);
}


void
Canvas::StrokeCircle(const GFX::point& center, uint16 radius, uint32 color)
{
	const int centerX = fOrigin.x + center.x;
	const int centerY = fOrigin.y + center.y;
	Painter painter(*this, color);
	WalkCircle(radius, [&](int x, int y) {
		painter.Pixel(centerX + x, centerY + y);
		painter.Pixel(centerX + x, centerY - y);
		painter.Pixel(centerX - x, centerY + y);
		painter.Pixel(centerX - x, centerY - y);
		painter.Pixel(centerX + y, centerY + x);
		painter.Pixel(centerX + y, centerY - x);
		painter.Pixel(centerX - y, centerY + x);
		painter.Pixel(centerX - y, centerY - x);
	});
}


void
Canvas::StrokeCircle(const GFX::point& center, uint16 radius, const GFX::Color& color)
{
	StrokeCircle(center, radius, _MapColor(color));
}


void
Canvas::FillCircle(const GFX::point& center, uint16 radius, uint32 color,
	const Pattern& pattern)
{
	const int centerX = fOrigin.x + center.x;
	const int centerY = fOrigin.y + center.y;
	Painter painter(*this, color, pattern);
	WalkCircle(radius, [&](int x, int y) {
		painter.Row(centerX - x, centerX + x, centerY + y);
		painter.Row(centerX - x, centerX + x, centerY - y);
		painter.Row(centerX - y, centerX + y, centerY + x);
		painter.Row(centerX - y, centerX + y, centerY - x);
	});
}


void
Canvas::FillCircle(const GFX::point& center, uint16 radius, const GFX::Color& color,
	const Pattern& pattern)
{
	FillCircle(center, radius, _MapColor(color), pattern);
}


void
Canvas::StrokePolygon(const Polygon& polygon, uint32 color)
{
	const int32 numPoints = polygon.CountPoints();
	if (numPoints <= 2)
		return;

	Painter painter(*this, color);
	for (int32 p = 0; p < numPoints; p++) {
		const GFX::point a = polygon.PointAt(p);
		const GFX::point b = polygon.PointAt((p + 1) % numPoints);
		painter.Line(fOrigin.x + a.x, fOrigin.y + a.y,
			fOrigin.x + b.x, fOrigin.y + b.y);
	}
}


void
Canvas::StrokePolygon(const Polygon& polygon, const GFX::Color& color)
{
	StrokePolygon(polygon, _MapColor(color));
}


void
Canvas::FillPolygon(const Polygon& polygon, uint32 color, const Pattern& pattern)
{
	const int32 numPoints = polygon.CountPoints();
	if (numPoints <= 2)
		return;

	Painter painter(*this, color, pattern);
	const SDL_Rect& visible = painter.Visible();
	// (in the polygon's coordinates)
	const GFX::rect frame = polygon.Frame();
	const int top = std::max<int>(frame.y, visible.y - fOrigin.y);
	const int bottom = std::min<int>(frame.y + frame.h,
		visible.y + visible.h - fOrigin.y);

	std::vector<int32> nodes;
	nodes.reserve(numPoints);
	for (int y = top; y < bottom; y++) {
		nodes.clear();
		for (int32 p = 0; p < numPoints; p++) {
			const GFX::point a = polygon.PointAt(p);
			const GFX::point b = polygon.PointAt((p + 1) % numPoints);
			if ((a.y < y && b.y >= y) || (a.y >= y && b.y < y)) {
				nodes.push_back(a.x
					+ (int32)(((int64)(y - a.y) * (b.x - a.x)) / (b.y - a.y)));
			}
		}

		std::sort(nodes.begin(), nodes.end());
		for (size_t i = 0; i + 1 < nodes.size(); i += 2)
			painter.Row(fOrigin.x + nodes[i], fOrigin.x + nodes[i + 1], fOrigin.y + y);
	}
}


void
Canvas::FillPolygon(const Polygon& polygon, const GFX::Color& color,
	const Pattern& pattern)
{
	FillPolygon(polygon, _MapColor(color), pattern);
}


void
Canvas::_DrawOldGlyph(const Font& font, int x, int y, uint8 ch, uint32 color,
	int scale)
{
	ClipSetter clip(*this);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
	font.DrawGlyph(fTarget, fOrigin.x + x, fOrigin.y + y, ch, color, scale);
#pragma GCC diagnostic pop
}

} // namespace jgame
