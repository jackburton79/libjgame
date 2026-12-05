/*
 * Bitmap.cpp
 *
 *  Created on: 29/mag/2012
 *      Author: stefano
 */

#include <jgame/Bitmap.h>
#include <jgame/GraphicsDefs.h>
#include <jgame/GraphicsEngine.h>
#include <jgame/Log.h>
#include <jgame/Polygon.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "SDL.h"

namespace jgame {


Bitmap::Bitmap(uint16 width, uint16 height, uint16 bitsPerPixel)
	:
	AutoDeletingReferenceable(),
	fMirrored(NULL),
	fMirrorStale(false),
	fOffset(GFX::kOrigin),
	fOwnsSurface(true)
{
	fSurface = SDL_CreateRGBSurface(SDL_SWSURFACE, width, height,
			bitsPerPixel, 0, 0, 0, 0);
	if (fSurface == nullptr)
		throw std::runtime_error("Bitmap: cannot create surface");
}



Bitmap::Bitmap(SDL_Surface* surface, bool ownsSurface)
	:
	AutoDeletingReferenceable(),
	fSurface(surface),
	fMirrored(NULL),
	fMirrorStale(false),
	fOffset(GFX::kOrigin),
	fOwnsSurface(ownsSurface)
{
}


/* virtual */
Bitmap::~Bitmap()
{
	if (fOwnsSurface)
		SDL_FreeSurface(fSurface);
	// (not delete: whoever has acquired the mirrored copy keeps it)
	if (fMirrored != NULL)
		fMirrored->Release();
}


void
Bitmap::Clear(uint32 color)
{
	SDL_Rect rect = { 0, 0, fSurface->w, fSurface->h };
	SDL_FillRect(fSurface, &rect, color);
}


void
Bitmap::SetColors(const GFX::Color* colors, uint8 start, int num)
{
	SDL_SetPaletteColors(fSurface->format->palette,
			reinterpret_cast<const SDL_Color*>(colors), start, num);
}


void
Bitmap::SetColors(const GFX::Color& color, uint8 start, int num)
{
	// (not an array of a size known only when running: that is not C++, and clang says so)
	std::vector<GFX::Color> colorList(num > 0 ? num : 0, color);
	SDL_SetPaletteColors(fSurface->format->palette,
			reinterpret_cast<const SDL_Color*>(colorList.data()), start, num);
}


void
Bitmap::GetPalette(GFX::Palette& palette) const
{
	const SDL_Palette* sdlPalette = fSurface->format->palette;
	if (sdlPalette == nullptr)
		return;
	const int count = std::min(sdlPalette->ncolors, 256);
	for (int c = 0; c < count; c++) {
		palette.colors[c].r = sdlPalette->colors[c].r;
		palette.colors[c].g = sdlPalette->colors[c].g;
		palette.colors[c].b = sdlPalette->colors[c].b;
		palette.colors[c].a = sdlPalette->colors[c].a;
	}
}


void
Bitmap::SetPalette(const GFX::Palette& palette)
{
	if (fSurface->format->palette == nullptr)
		return;
	SDL_Color sdlPalette[256];
	for (uint16 c = 0; c < 256; c++) {
		sdlPalette[c].r = palette.colors[c].r;
		sdlPalette[c].g = palette.colors[c].g;
		sdlPalette[c].b = palette.colors[c].b;
		sdlPalette[c].a = palette.colors[c].a;
	}

	SDL_SetPaletteColors(fSurface->format->palette, sdlPalette, 0,
		std::min(fSurface->format->palette->ncolors, 256));
}


bool
Bitmap::GetColorKey(uint32& colorKey) const
{
	return SDL_GetColorKey(fSurface, &colorKey) == 0;
}


void
Bitmap::SetColorKey(uint32 index, bool on)
{
	SDL_SetColorKey(fSurface, on ? SDL_TRUE|SDL_RLEACCEL : 0, index);
}


void
Bitmap::SetColorKey(uint8 r, uint8 g, uint8 b, bool on)
{
	SDL_SetColorKey(fSurface,
			on ? SDL_TRUE|SDL_RLEACCEL : 0,
			SDL_MapRGB(fSurface->format, r, g, b));
}


void
Bitmap::SetAlpha(uint8 value, bool on)
{
	if (value == 255) {
		std::cerr << Log::InRed("BUG! SetAlpha(255) fails. Use SetAlpha(254)!") << std::endl;
		value = 254;		
	}

	SDL_SetSurfaceAlphaMod(fSurface, value);
	if (on)
		SDL_SetSurfaceBlendMode(fSurface, SDL_BLENDMODE_BLEND);
	//else
		//SDL_SetSurfaceBlendMode(fSurface, SDL_BLENDMODE_NONE);
}


// The following methods require the bitmap locked
uint32
Bitmap::GetPixel(uint16 x, uint16 y) const
{
	int bpp = fSurface->format->BytesPerPixel;
	Uint8 *p = reinterpret_cast<Uint8*>(fSurface->pixels) + y * fSurface->pitch + x * bpp;

	switch (bpp) {
		case 1:
			return *p;
			break;
		case 2:
			return *reinterpret_cast<Uint16*>(p);
			break;
		case 3:
			if (SDL_BYTEORDER == SDL_BIG_ENDIAN)
				return p[0] << 16 | p[1] << 8 | p[2];
			else
				return p[0] | p[1] << 8 | p[2] << 16;
			break;
		case 4:
			return *reinterpret_cast<Uint32*>(p);
			break;
		default:
			return 0;
	}
}


void
Bitmap::PutPixel(int32 x, int32 y, const uint32 color)
{
	if (x < 0 || y < 0 || x >= fSurface->w || y >= fSurface->h)
		return;

	uint32 bytesPerPixel = fSurface->format->BytesPerPixel;
	uint32 offset = fSurface->pitch * y + x * bytesPerPixel;

	memcpy(reinterpret_cast<uint8*>(fSurface->pixels) + offset, &color, bytesPerPixel);
}


void
Bitmap::StrokeLine(int32 x1, int32 y1,
			int32 x2, int32 y2, const uint32 color)
{
	int cycle;
	int deltaX = x2 - x1;
	int deltaY = y2 - y1;
	int stepX = std::signbit(deltaX) ? -1 : 1;
	deltaX = std::abs(deltaX);
	int stepY = std::signbit(deltaY) ? -1 : 1;
	deltaY = std::abs(deltaY);
	if (deltaY < deltaX) {
		cycle = deltaX >> 1;
		while (x1 != x2) {
			PutPixel(x1, y1, color);
			cycle += deltaY;
			if (cycle > deltaX) {
				cycle -= deltaX;
				y1 += stepY;
			}
			x1 += stepX;
		}
		PutPixel(x1, y1, color);
	}
	cycle = deltaY >> 1;
	while (y1 != y2) {
		PutPixel(x1, y1, color);
		cycle += deltaX;
		if (cycle > deltaY) {
			cycle -= deltaY;
			x1 += stepX;
		}
		y1 += stepY;
	}
	PutPixel(x1, y1, color);
}


void
Bitmap::StrokeRect(const GFX::rect& rect, const uint32 color)
{
	StrokeLine(rect.x, rect.y, rect.x + rect.w, rect.y, color);
	StrokeLine(rect.x + rect.w, rect.y, rect.x + rect.w, rect.y + rect.h, color);
	StrokeLine(rect.x, rect.y, rect.x, rect.y + rect.h, color);
	StrokeLine(rect.x, rect.y + rect.h, rect.x + rect.w, rect.y + rect.h, color);
}


void
Bitmap::FillRect(const GFX::rect& rect, const uint32 color)
{
	SDL_Rect sdlRect;
	GFXRectToSDLRect(&rect, &sdlRect);
	SDL_FillRect(fSurface, &sdlRect, color);
}


void
Bitmap::FillRectDithered(const GFX::rect& rect, const uint32 color, uint8 level)
{
	// The order in which the pixels of each 4x4 square get painted (a Bayer matrix)
	static const uint8 kOrder[4][4] = {
		{ 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 }
	};
	if (level == 0)
		return;

	const int left = std::max((int)rect.x, 0);
	const int top = std::max((int)rect.y, 0);
	const int right = std::min((int)rect.x + rect.w, fSurface->w);
	const int bottom = std::min((int)rect.y + rect.h, fSurface->h);
	for (int y = top; y < bottom; y++) {
		for (int x = left; x < right; x++) {
			if (kOrder[y & 3][x & 3] < level)
				PutPixel(x, y, color);
		}
	}
}


void
Bitmap::StrokePolygon(const Polygon& polygon, const uint32 color)
{
	const int32 numPoints = polygon.CountPoints();
	if (numPoints <= 2)
		return;

	for (int32 c = 0; c < numPoints; c++) {
		const GFX::point &pt = polygon.PointAt(c);
		const GFX::point &nextPt = (c == numPoints - 1) ?
				polygon.PointAt(0) : polygon.PointAt(c + 1);

		StrokeLine(pt.x, pt.y, nextPt.x, nextPt.y, color);
	}
}


void
Bitmap::StrokePolygon(const Polygon& polygon, const uint32 color,
						int32 xOffset, int32 yOffset)
{
	if (polygon.CountPoints() <= 2)
		return;

	Polygon newPolygon = polygon;
	newPolygon.OffsetBy(xOffset, yOffset);
	StrokePolygon(newPolygon, color);
}


void
Bitmap::FillPolygon(const Polygon& polygon, uint32 color)
{
	const auto frame = polygon.Frame();
	const int32 numPoints = polygon.CountPoints();
	const sint16 top = std::max<sint16>(frame.y, 0);
	const sint16 bottom = std::min<sint16>(frame.y + frame.h, Height());

	std::vector<int32> nodes;
	nodes.reserve(numPoints);
	for (sint16 y = top; y < bottom; y++) {
		nodes.clear();

		for (int32 p = 0; p < numPoints; p++) {
			const GFX::point& a = polygon.PointAt(p);
			const GFX::point& b = polygon.PointAt((p + 1) % numPoints);

			if ((a.y < y && b.y >= y)
				|| (a.y >= y && b.y < y)) {
				nodes.push_back(
					a.x + ((int64)(y - a.y)
						* (b.x - a.x))
						/ (b.y - a.y));
			}
		}

		std::sort(nodes.begin(), nodes.end());
		for (size_t i = 0; i + 1 < nodes.size(); i += 2) {
			StrokeLine(nodes[i], y, nodes[i + 1], y, color);
		}
	}
}


void
Bitmap::FillPolygon(const Polygon& polygon, const uint32 color,
					int32 xOffset, int32 yOffset)
{
	Polygon newPolygon = polygon;
	newPolygon.OffsetBy(xOffset, yOffset);
	FillPolygon(newPolygon, color);
}


static void
PutCirclePixels(Bitmap* bitmap, const int centerX, const int centerY,
		const int x, const int y, const uint32 color)
{
	bitmap->PutPixel(centerX + x, centerY + y, color);
	bitmap->PutPixel(centerX + x, centerY - y, color);
	bitmap->PutPixel(centerX - x, centerY + y, color);
	bitmap->PutPixel(centerX - x, centerY - y, color);
	bitmap->PutPixel(centerX + y, centerY + x, color);
	bitmap->PutPixel(centerX + y, centerY - x, color);
	bitmap->PutPixel(centerX - y, centerY + x, color);
	bitmap->PutPixel(centerX - y, centerY - x, color);
}


void
Bitmap::StrokeCircle(const int16& centerX, const int16& centerY, const uint32 radius,
		const uint32 color)
{
	// (signed: y goes below zero when the radius is 0)
	int x = 0;
	int y = static_cast<int>(radius);
	int decision = 3 - 2 * y;
	while (x <= y) {
		PutCirclePixels(this, centerX, centerY, x, y, color);
		if (decision < 0)
			decision = decision + (4 * x) + 6;
		else {
			decision = decision + 4 * (x - y) + 10;
			y--;
		}
		x++;
	}
}


// Fills up to the outline StrokeCircle() draws for `radius` - 1
void
Bitmap::FillCircle(const int16& centerX, const int16& centerY, const uint32 radius,
		const uint32 color)
{
	if (radius == 0)
		return;
	int x = 0;
	int y = static_cast<int>(radius) - 1;
	int decision = 3 - 2 * y;
	while (x <= y) {
		StrokeLine(centerX - x, centerY + y, centerX + x, centerY + y, color);
		StrokeLine(centerX - x, centerY - y, centerX + x, centerY - y, color);
		StrokeLine(centerX - y, centerY + x, centerX + y, centerY + x, color);
		StrokeLine(centerX - y, centerY - x, centerX + y, centerY - x, color);
		if (decision < 0)
			decision = decision + (4 * x) + 6;
		else {
			decision = decision + 4 * (x - y) + 10;
			y--;
		}
		x++;
	}
}

// end


void
Bitmap::BlitTo(Bitmap* target, const GFX::point& where) const
{
	GFX::rect sourceRect = { 0, 0, Width(), Height() };
	GFX::rect destRect = sourceRect.OffsetByCopy(where.x, where.y);
	GraphicsEngine::BlitBitmap(this, &sourceRect, target, &destRect);
}


Bitmap*
Bitmap::GetMirrored() const
{
	Bitmap* self = const_cast<Bitmap*>(this);
	if (fMirrored == NULL) {
		self->fMirrored = Clone();
		fMirrored->Mirror();
	} else if (fMirrorStale) {
		// Made again inside the same Bitmap, so that pointers to it stay good
		Bitmap* fresh = Clone();
		fresh->Mirror();
		std::swap(fMirrored->fSurface, fresh->fSurface);
		std::swap(fMirrored->fOwnsSurface, fresh->fOwnsSurface);
		fMirrored->fOffset = fresh->fOffset;
		// what was mirrored from the copy is old too
		fMirrored->InvalidateMirror();
		fresh->Release();
	}
	self->fMirrorStale = false;

	return fMirrored;
}


void
Bitmap::InvalidateMirror()
{
	fMirrorStale = true;
}


// Upside down
void
Bitmap::Flip()
{
	SDL_LockSurface(fSurface);
	uint8* pixels = reinterpret_cast<uint8*>(fSurface->pixels);
	const int rowBytes = (fSurface->w * fSurface->format->BitsPerPixel + 7) / 8;
	for (int top = 0, bottom = fSurface->h - 1; top < bottom; top++, bottom--) {
		uint8* topRow = pixels + top * fSurface->pitch;
		std::swap_ranges(topRow, topRow + rowBytes, pixels + bottom * fSurface->pitch);
	}
	SDL_UnlockSurface(fSurface);
}


void
Bitmap::SetPosition(uint16 x, uint16 y)
{
	fOffset.x = x;
	fOffset.y = y;
}


bool
Bitmap::Lock() const
{
	SDL_LockSurface(fSurface);
	return true;
}


void
Bitmap::Unlock() const
{
	SDL_UnlockSurface(fSurface);
}


void*
Bitmap::Pixels() const
{
	return fSurface->pixels;
}


// `data` holds `height` rows of `width` pixels, of the bitmap's depth; what
// doesn't fit in the bitmap is left out
void
Bitmap::ImportData(const void* data, uint32 width, uint32 height)
{
	const uint32 bits = fSurface->format->BitsPerPixel;
	const size_t sourcePitch = ((size_t)width * bits + 7) / 8;
	const size_t rowBytes = std::min(sourcePitch,
		((size_t)fSurface->w * bits + 7) / 8);
	const uint32 rows = std::min(height, (uint32)fSurface->h);

	SDL_LockSurface(fSurface);
	const uint8 *ptr = reinterpret_cast<const uint8*>(data);
	uint8 *surfacePixels = reinterpret_cast<uint8*>(fSurface->pixels);
	for (uint32 y = 0; y < rows; y++) {
		memcpy(surfacePixels, ptr + y * sourcePitch, rowBytes);
		surfacePixels += fSurface->pitch;
	}
	SDL_UnlockSurface(fSurface);
}


GFX::rect
Bitmap::Frame() const
{
	return GFX::rect(fOffset.x, fOffset.y, Width(), Height());
}


uint16
Bitmap::Width() const
{
	return static_cast<uint16>(fSurface->w);
}


uint16
Bitmap::Height() const
{
	return static_cast<uint16>(fSurface->h);
}


uint16
Bitmap::Pitch() const
{
	return fSurface->pitch;
}


uint16
Bitmap::BitsPerPixel() const
{
	return fSurface->format->BitsPerPixel;
}


void
Bitmap::GetRGBColor(uint32 color, uint8& r, uint8& g, uint8& b)
{
	SDL_GetRGB(color, fSurface->format, &r, &g, &b);
}


uint32
Bitmap::MapRGBColor(const uint8 r, const uint8 g, const uint8 b)
{
	return SDL_MapRGB(fSurface->format, r, g, b);
}


Bitmap*
Bitmap::Clone() const
{
	// Makes a copy of the original surface
	SDL_Surface* surface = SDL_ConvertSurface(fSurface,
							fSurface->format, SDL_SWSURFACE);
	
	Bitmap* newBitmap = new Bitmap(surface, true);
	
	newBitmap->fOffset = fOffset;

	return newBitmap;
}


SDL_Surface*
Bitmap::Surface() const
{
	return fSurface;
}


void
Bitmap::Dump() const
{
	std::cout << "Bitmap " << this << std::endl;
	SDL_LockSurface(fSurface);
	for (int32 y = 0; y < fSurface->h; y++) {
		for (int32 x = 0; x < fSurface->w; x++) {
			uint8* pixel = reinterpret_cast<uint8*>(fSurface->pixels)
				+ y * fSurface->pitch + x;
			std::cout << (int)*pixel << " ";
		}
		std::cout << std::endl;
	}
	SDL_UnlockSurface(fSurface);
}


/* static */
Bitmap*
Bitmap::Load(const char* fileName)
{
	SDL_Surface *surface = SDL_LoadBMP(fileName);
	if (surface == NULL)
		return NULL;

	return new Bitmap(surface);
}


/* static */
Bitmap*
Bitmap::Load(const void* data, const size_t size)
{
	SDL_RWops *rw = SDL_RWFromMem(const_cast<void*>(data), size);
	if (rw == nullptr)
		return nullptr;

	SDL_Surface *surface = SDL_LoadBMP_RW(rw, 1);
	if (surface == nullptr)
		return nullptr;

	return new Bitmap(surface);
}


bool
Bitmap::Save(const char* fileName) const
{
	return SDL_SaveBMP(fSurface, fileName) == 0;
}


void
Bitmap::Mirror()
{
	SDL_LockSurface(fSurface);

	// Swap whole pixels, whatever their size
	const int bytesPerPixel = fSurface->format->BytesPerPixel;
	uint8* sourcePixels = reinterpret_cast<uint8*>(fSurface->pixels);
	for (int y = 0; y < fSurface->h; y++) {
		uint8* destPtr = sourcePixels + (fSurface->w - 1) * bytesPerPixel;
		uint8* sourcePtr = sourcePixels;
		while (sourcePtr < destPtr) {
			std::swap_ranges(sourcePtr, sourcePtr + bytesPerPixel, destPtr);
			sourcePtr += bytesPerPixel;
			destPtr -= bytesPerPixel;
		}
		sourcePixels += fSurface->pitch;
	}
	SDL_UnlockSurface(fSurface);

	uint16 newX = std::max(Frame().x - Width(), 0);
	SetPosition(newX, fOffset.y);
}


// DataBitmap
DataBitmap::DataBitmap(void* data, uint16 width, uint16 height, uint16 depth, bool ownsData)
	:
	Bitmap(SDL_CreateRGBSurfaceFrom(data, width,
							height, depth, (width * depth + 7) / 8, 0, 0, 0, 0), true),
	fData(reinterpret_cast<uint8*>(data)),
	fOwns(ownsData)
{
	// SDL_CreateRGBSurfaceFrom doesn't free the passed data,
	// that's why we have to create a custom Bitmap class
	if (fSurface == nullptr)
		throw std::runtime_error("DataBitmap: cannot create surface");
}


DataBitmap::~DataBitmap()
{
	if (fOwns)
		delete[] fData;
}

} // namespace jgame
