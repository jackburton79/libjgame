/*
 * Pattern.cpp
 */

#include <jgame/Pattern.h>

#include <algorithm>

namespace jgame {


Pattern::Pattern()
{
	std::fill(fRows, fRows + 8, 0xFF);
}


Pattern::Pattern(const uint8 (&rows)[8])
{
	std::copy(rows, rows + 8, fRows);
}


/* static */
Pattern
Pattern::Dither(int level)
{
	// The order in which the pixels of each 4x4 square get painted (a Bayer matrix)
	static const uint8 kOrder[4][4] = {
		{ 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 }
	};
	Pattern pattern;
	for (int y = 0; y < 8; y++) {
		pattern.fRows[y] = 0;
		for (int x = 0; x < 8; x++) {
			if (kOrder[y & 3][x & 3] < level)
				pattern.fRows[y] |= 0x80 >> x;
		}
	}
	return pattern;
}


bool
Pattern::IsSolid() const
{
	return std::all_of(fRows, fRows + 8, [](uint8 row) { return row == 0xFF; });
}

} // namespace jgame
