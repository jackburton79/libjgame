#include <jgame/Bitmap.h>
#include <jgame/Polygon.h>

#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace jgame {


Polygon::Polygon()
	:
	fFlags(0)
{
}


GFX::rect
Polygon::Frame() const
{
	return fFrame;
}


void
Polygon::SetFrame(const int16 left, const int16 right,
			const int16 top, const int16 bottom)
{
	fFrame.x = left;
	fFrame.y = top;
	fFrame.w = right - left;
	fFrame.h = bottom - top;
}


uint8
Polygon::Flags() const
{
	return fFlags;
}


void
Polygon::SetFlags(const uint8 flags)
{
	fFlags = flags;
}


bool
Polygon::AddPoints(GFX::point *points, int32 num)
{
	if (num <= 0)
		return num == 0;

	fPoints.insert(fPoints.end(), points, points + num);

	// Recalculate Bounds
	// Seems like some polygons in some games have a wrong bounding box.
	sint16 left = fPoints[0].x;
	sint16 top = fPoints[0].y;
	sint16 right = left;
	sint16 bottom = top;
	for (const GFX::point& point : fPoints) {
		left = std::min(left, point.x);
		right = std::max(right, point.x);
		top = std::min(top, point.y);
		bottom = std::max(bottom, point.y);
	}

	fFrame.x = left;
	fFrame.y = top;
	fFrame.w = right - left;
	fFrame.h = bottom - top;

	return true;
}


bool
Polygon::AddPoint(const int16 x, const int16 y)
{
	GFX::point pt = {x, y};
	return AddPoints(&pt, 1);
}


int32
Polygon::CountPoints() const
{
	return static_cast<int32>(fPoints.size());
}


GFX::point
Polygon::PointAt(int32 i) const
{
	if (i < 0 || i >= CountPoints())
		throw std::range_error("Polygon::PointAt()");

	return fPoints[i];
}


void
Polygon::OffsetBy(int32 x, int32 y)
{
	for (GFX::point& point : fPoints)
		point.OffsetBy(x, y);

	fFrame.OffsetBy(x, y);
}


bool
Polygon::Contains(const int16 x, const int16 y) const
{
	if (!fFrame.Contains(x, y))
		return false;
	bool contains = false;
	for (int32 i = 0, j = CountPoints() - 1; i < CountPoints(); j = i++) {
		if (((fPoints[i].y > y) != (fPoints[j].y > y)) &&
				(x < (fPoints[j].x - fPoints[i].x) * (y-fPoints[i].y) / (fPoints[j].y - fPoints[i].y) + fPoints[i].x) )
			contains = !contains; 
	}
	return contains;
}


void
Polygon::Print() const
{
	if (fPoints.empty())
		return;

	printf("Vertices:\n");
	for (int32 v = 0; v < CountPoints(); v++) {
		printf("\tvertex %d: x: %d, y: %d\n",
			v, fPoints[v].x, fPoints[v].y);
	}

	printf("Bounding box:\n");
	printf("\t%d - %d\n", fFrame.x, fFrame.x + fFrame.w);
	printf("\t%d - %d\n", fFrame.y, fFrame.y + fFrame.h);
	printf("Flags: 0x%x\n", fFlags);
}

} // namespace jgame
