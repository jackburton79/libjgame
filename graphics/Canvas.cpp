/*
 * Canvas.cpp
 */

#include <jgame/Canvas.h>

#include <jgame/Bitmap.h>
#include <jgame/GraphicsEngine.h>

#include <algorithm>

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

} // namespace jgame
