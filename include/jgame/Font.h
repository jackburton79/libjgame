/*
 * Font.h
 *
 * Derive from Font to use your own fonts. Font::Builtin() is a small 3x5 pixel font,
 * with upper case letters, digits and some punctuation.
 *
 * Each byte of a string is a character. To support UTF-8, override TextWidth() and
 * DrawText() too.
 */
#pragma once

#include <jgame/Bitmap.h>
#include <jgame/Canvas.h>

#include <string>

namespace jgame {

class Font {
public:
	virtual ~Font();

	// The height of a line
	virtual int Height() const = 0;
	// The width of `ch` with the space after it; 0 if the font does not have it
	virtual int Advance(uint8 ch) const = 0;
	// The width of `ch` alone
	virtual int GlyphWidth(uint8 ch) const = 0;
	// Draws `ch` in a line that starts at (x, y), `scale` times bigger. `color` is in
	// the bitmap's format (see Bitmap::MapRGBColor()). Every font must override this.
	virtual void DrawGlyph(Canvas& canvas, int x, int y, uint8 ch, uint32 color,
		int scale = 1) const;

	virtual int TextWidth(const std::string& text, int scale = 1) const;
	virtual void DrawText(Canvas& canvas, int x, int y, const std::string& text,
		uint32 color, int scale = 1) const;
	// Centred on `centreX`, with a shadow
	void DrawCentered(Canvas& canvas, int centreX, int y, const std::string& text,
		uint32 color, int scale = 1) const;

	// Deprecated: use the ones with a Canvas. See MIGRATING.md.
	[[deprecated("use the one with a Canvas")]]
	virtual void DrawGlyph(Bitmap* target, int x, int y, uint8 ch, uint32 color,
		int scale = 1) const;
	[[deprecated("use the one with a Canvas")]]
	virtual void DrawText(Bitmap* target, int x, int y, const std::string& text,
		uint32 color, int scale = 1) const;
	[[deprecated("use the one with a Canvas")]]
	void DrawCentered(Bitmap* target, int centreX, int y, const std::string& text,
		uint32 color, int scale = 1) const;

	// Removes from `string` the first line that fits in `maxWidth`, and returns it.
	// Call it until `string` is empty to split a text into lines. `truncatedWidth`
	// gets the width of the line.
	std::string TruncateString(std::string& string, int maxWidth,
		int* truncatedWidth = nullptr, int scale = 1) const;

	static const Font& Builtin();
};


class BuiltinFont final : public Font {
public:
	static constexpr int kGlyphW = 3;
	static constexpr int kGlyphH = 5;
	static constexpr int kAdvance = 4;

	virtual int Height() const override;
	virtual int Advance(uint8 ch) const override;
	virtual int GlyphWidth(uint8 ch) const override;
	using Font::DrawGlyph;
	virtual void DrawGlyph(Canvas& canvas, int x, int y, uint8 ch, uint32 color,
		int scale = 1) const override;
};

} // namespace jgame
