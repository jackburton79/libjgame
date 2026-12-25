/*
 * Polygon.h
 */
#pragma once

#include <jgame/Bitmap.h>
#include <jgame/GraphicsDefs.h>

#include <vector>

namespace jgame {

class Polygon {
public:
	Polygon();

	// The rect that contains all the points
	GFX::rect Frame() const;
	void SetFrame(const int16 x_min, const int16 x_max,
			const int16 y_min, const int16 y_max);

	uint8 Flags() const;
	void SetFlags(const uint8 flags);

	bool AddPoints(GFX::point *points, int32 count);
	bool AddPoint(const int16 x, const int16 y);

	GFX::point PointAt(int32 i) const;
	int32 CountPoints() const;

	void OffsetBy(int32 x, int32 y);

	bool Contains(const int16 x, const int16 y) const;

	void Print() const;

private:
	std::vector<GFX::point> fPoints;
	GFX::rect fFrame;
	uint8 fFlags;
};

} // namespace jgame
