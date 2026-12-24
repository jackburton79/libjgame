/*
 * GraphicsDefs.cpp
 *
 *  Created on: 03/apr/2015
 *      Author: stefano
 */

#include <jgame/GraphicsDefs.h>

#include <jgame/Bitmap.h>
#include <jgame/Canvas.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <SDL.h>

namespace jgame {

namespace GFX {

Color
Tinted(const Color& color, float hue, float saturation, float value)
{
	// RGB -> HSV, turn, and back
	const float r = color.r / 255.0f, g = color.g / 255.0f, b = color.b / 255.0f;
	const float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn;
	float h = 0;
	if (d > 0) {
		if (mx == r)
			h = std::fmod((g - b) / d, 6.0f);
		else if (mx == g)
			h = (b - r) / d + 2;
		else
			h = (r - g) / d + 4;
		h *= 60;
		if (h < 0)
			h += 360;
	}
	float s = mx > 0 ? d / mx : 0, v = mx;
	h = std::fmod(h + hue + 720.0f, 360.0f);
	s = std::min(1.0f, std::max(0.0f, s * saturation));
	v = std::min(1.0f, std::max(0.0f, v * value));
	const float cc = v * s, x = cc * (1 - std::fabs(std::fmod(h / 60, 2.0f) - 1)), m = v - cc;
	float rr = 0, gg = 0, bb = 0;
	if (h < 60) { rr = cc; gg = x; }
	else if (h < 120) { rr = x; gg = cc; }
	else if (h < 180) { gg = cc; bb = x; }
	else if (h < 240) { gg = x; bb = cc; }
	else if (h < 300) { rr = x; bb = cc; }
	else { rr = cc; bb = x; }
	auto byte = [](float f) { return (uint8)std::lround(std::min(1.0f, std::max(0.0f, f)) * 255); };
	return Color(byte(rr + m), byte(gg + m), byte(bb + m), color.a);
}


Color
Blended(const Color& from, const Color& to, float amount)
{
	amount = std::min(1.0f, std::max(0.0f, amount));
	auto mix = [&](int a, int b) { return (uint8)std::lround(a * (1 - amount) + b * amount); };
	return Color(mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b), mix(from.a, to.a));
}


Color
Darkened(const Color& color, float amount)
{
	return Blended(color, Color(0, 0, 0, color.a), amount);
}


	// TODO: Move away from here: we use these from bgemu 
GFX::Palette* kPaletteRed;
GFX::Palette* kPaletteBlue;
GFX::Palette* kPaletteYellow;
GFX::Palette* kPaletteBlack;

const GFX::point kOrigin = { 0, 0 };


// GFX::point
point::point()
	:
	x(0),
	y(0)
{
}


point::point(int16 _x, int16 _y)
	:
	x(_x),
	y(_y)
{
}


point&
point::OffsetBy(const sint16& offsetX, const sint16& offsetY)
{
	x += offsetX;
	y += offsetY;
	return *this;
}


point
point::OffsetByCopy(const sint16& offsetX, const sint16& offsetY) const
{
	GFX::point newPoint = *this;
	newPoint.x += offsetX;
	newPoint.y += offsetY;
	return newPoint;
}


void
point::Print() const
{
	std::cout << "x: " << x << ", y: " << y << std::endl;
}


point
operator+(const point& pointA, const point& pointB)
{
	return point(pointA.x + pointB.x, pointA.y + pointB.y);
}


point
operator-(const point& pointA, const point& pointB)
{
	return point(pointA.x - pointB.x, pointA.y - pointB.y);
}


// GFX::rect
rect::rect()
	:
	x(0),
	y(0),
	w(0),
	h(0)
{
}


rect::rect(sint16 _x, sint16 _y, uint16 width, uint16 height)
	:
	x(_x),
	y(_y),
	w(width),
	h(height)
{
}



GFX::point
rect::LeftTop() const
{
	GFX::point point = {x, y};
	return point;
}


GFX::point
rect::Center() const
{
	return GFX::point(x + w / 2, y + h / 2);
}


GFX::point
rect::RightBottom() const
{
	return GFX::point(x + w, y + h);
}


bool
rect::Contains(const int16& pointX, const int16& pointY) const
{
	if (pointX >= x && pointX <= x + w
			&& pointY >= y && pointY <= y + h)
		return true;
	return false;
}


bool
rect::Intersects(const GFX::rect &rectB) const
{
	return !(x > rectB.x + rectB.w
			|| y > rectB.y + rectB.h
			|| x + w < rectB.x
			|| y + h < rectB.y);
}


GFX::rect&
rect::OffsetBy(const sint16& offsetX, const sint16& offsetY)
{
	x += offsetX;
	y += offsetY;
	return *this;
}


GFX::rect
rect::OffsetByCopy(const sint16& offsetX, const sint16& offsetY) const
{
	GFX::rect newRect = *this;
	newRect.x += offsetX;
	newRect.y += offsetY;
	return newRect;
}


GFX::rect&
rect::OffsetTo(const sint16& offsetX, const sint16& offsetY)
{
	x = offsetX;
	y = offsetY;
	return *this;
}


GFX::rect
rect::OffsetToCopy(const sint16& offsetX, const sint16& offsetY) const
{
	GFX::rect newRect = *this;
	newRect.x = offsetX;
	newRect.y = offsetY;
	return newRect;
}


// Centers this rect (keeping its own w/h) inside the argument rect
GFX::rect&
rect::CenterIn(const GFX::rect& rect)
{
	x = rect.x + (rect.w - w) / 2;
	y = rect.y + (rect.h - h) / 2;
	return *this;
}


void
rect::Print() const
{
	std::cout << std::dec;
	std::cout << "Rect: x: " << x << ", y: " << y;
	std::cout << ", w: " << w << ", h: " << h << std::endl;
}


void
GFXRectToSDLRect(const rect* source, SDL_Rect* dest)
{
	dest->x = (int)source->x;
	dest->y = (int)source->y;
	dest->w = (int)source->w;
	dest->h = (int)source->h;
}


void
SDLRectToGFXRect(const SDL_Rect* source, rect* dest)
{
	dest->x = (sint16)source->x;
	dest->y = (sint16)source->y;
	dest->w = (uint16)source->w;
	dest->h = (uint16)source->h;
}


Palette::Palette()
{
}


Palette::Palette(const GFX::Palette& palette)
{
	*this = palette;
}


Palette::Palette(const GFX::Color& start, const GFX::Color& end)
{
	// TODO: this is used only by text rendering, at the moment.
	// in theory should be a gradient, but for text it doesn't work
	colors[0].r = 0;
	colors[0].g = 255;
	colors[0].b = 0;
	colors[0].a = 0;
	for (int c = 1; c < 256; c++) {
		colors[c].r = end.r + (uint8)(((start.r - end.r) * c ) / 255);
		colors[c].g = end.g + (uint8)(((start.g - end.g) * c ) / 255);
		colors[c].b = end.b + (uint8)(((start.b - end.b) * c ) / 255);
		colors[c].a = end.a + (uint8)(((start.a - end.a) * c ) / 255);
	}
}


Palette&
Palette::operator=(const Palette& palette)
{
	for (int c = 0; c < 256; c++) {
		colors[c] = palette.colors[c];
	}

	return *this;
}


void
Palette::Dump() const
{
	std::cout << "Palette:" << std::endl;
	for (int c = 0; c < 256; c++) {
		std::cout << std::dec;
		std::cout << "color " << c << ":" << std::endl;
		std::cout << (int)colors[c].r << ", " << (int)colors[c].g << ", ";
		std::cout << (int)colors[c].b << ", " << (int)colors[c].a << std::endl;
	}
}


static void
FillBlock(Bitmap* bitmap, uint16 x, uint16 y, uint32 color)
{
	GFX::rect rect(x, y, 8, 8);
	Canvas(bitmap).FillRect(rect, color);
}


void
Palette::Dump(const char* fileName) const
{
	int blockSize = 8;

	Bitmap* bitmap = new Bitmap(16 * blockSize, 16 * blockSize, 8);
	bitmap->SetPalette(*this);
	int c = 0;
	for (int y = 0; y < bitmap->Height(); y += blockSize) {
		for (int x = 0; x < bitmap->Width(); x += blockSize) {
			uint32 color = bitmap->MapRGBColor(colors[c].r, colors[c].g, colors[c].b);
			FillBlock(bitmap, x, y, color);
			c++;
		}
	}
	bitmap->Save(fileName);
	bitmap->Release();
}


bool
InitializeGlobalPalettes()
{
	const GFX::Color kTransparentColor = { 0, 255, 0, 0 };
	try {
		kPaletteRed = new GFX::Palette();
		kPaletteBlue = new GFX::Palette();
		kPaletteYellow = new GFX::Palette();
		kPaletteBlack = new GFX::Palette();

		kPaletteRed->colors[0] = kTransparentColor;
		kPaletteBlue->colors[0] = kTransparentColor;
		kPaletteYellow->colors[0] = kTransparentColor;
		kPaletteBlack->colors[0] = kTransparentColor;

		for (int c = 1; c < 256; c++) {
			kPaletteRed->colors[c].r = 230;
			kPaletteRed->colors[c].g = 0;
			kPaletteRed->colors[c].b = 0;
			kPaletteRed->colors[c].a = 0;

			kPaletteYellow->colors[c].r = 155;
			kPaletteYellow->colors[c].g = 200;
			kPaletteYellow->colors[c].b = 0;
			kPaletteYellow->colors[c].a = 0;

			kPaletteBlue->colors[c].r = 0;
			kPaletteBlue->colors[c].g = 0;
			kPaletteBlue->colors[c].b = 135;
			kPaletteBlue->colors[c].a = 0;

			kPaletteBlack->colors[c].r = 0;
			kPaletteBlack->colors[c].g = 0;
			kPaletteBlack->colors[c].b = 0;
			kPaletteBlack->colors[c].a = 0;
		}
	} catch (...) {
		return false;
	}
	return true;
}


void
DestroyGlobalPalettes()
{
	delete kPaletteRed;
	delete kPaletteBlue;
	delete kPaletteYellow;
	delete kPaletteBlack;
	kPaletteRed = kPaletteBlue = kPaletteYellow = kPaletteBlack = nullptr;
}


}

} // namespace jgame
