/*
 * Pattern.h
 *
 * Which pixels the Fill methods of Canvas paint. The others are left as they are.
 *
 *   canvas.FillRect(rect, black, Pattern::Dither());	// every other pixel
 */
#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {

class Pattern {
public:
	// A full pattern
	Pattern();
	// 8x8 pixels, a byte per row. The highest bit is the leftmost pixel.
	explicit Pattern(const uint8 (&rows)[8]);

	// Paints `level` pixels out of kDitherLevels, evenly spread
	static const int kDitherLevels = 16;
	static Pattern Dither(int level = kDitherLevels / 2);

	bool IsSolid() const;
	bool IsSet(int x, int y) const
	{
		return (fRows[y & 7] & (0x80 >> (x & 7))) != 0;
	}

private:
	uint8 fRows[8];
};

} // namespace jgame
