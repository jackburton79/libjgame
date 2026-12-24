/*
 * Pattern.h
 *
 * Which pixels the Fill...() methods of Canvas paint: 8 by 8 of them, repeated
 * over the bitmap. The others are left as they were, so a pattern darkens or
 * tints what is there without blending.
 *
 *   canvas.FillRect(rect, black, Pattern::Dither());	// every other pixel
 *
 * The pattern follows the bitmap, not what is filled nor the origin of the
 * canvas: shapes next to each other fit together.
 */
#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {

class Pattern {
public:
	// All the pixels
	Pattern();
	// A byte for each row, from the top; the highest bit is the pixel on the left
	explicit Pattern(const uint8 (&rows)[8]);

	// `level` pixels of every kDitherLevels, evenly spread (an ordered dither):
	// 0 is none, half of them, as it is if you don't say, is a chequerboard and
	// kDitherLevels is all. Each level has the pixels of the one before.
	static const int kDitherLevels = 16;
	static Pattern Dither(int level = kDitherLevels / 2);

	bool IsSolid() const;
	// Whether the pixel (x, y) of the bitmap is painted
	bool IsSet(int x, int y) const
	{
		return (fRows[y & 7] & (0x80 >> (x & 7))) != 0;
	}

private:
	uint8 fRows[8];
};

} // namespace jgame
