#include "common.h"
#include "Range2D.h"
#include "General.h"

CRange2D::CRange2D(CVector2D _min, CVector2D _max) : min(_min), max(_max) {}

bool
CRange2D::IsInRange(CVector2D vec)
{
	return min.x < vec.x && max.x > vec.x && min.y < vec.y && max.y > vec.y;
}

void
CRange2D::DebugShowRange(Real, int)
{
}

CVector2D
CRange2D::GetRandomPointInRange()
{
	int distX = (int)Abs(max.x - min.x);
	int distY = (int)Abs(max.y - min.y);

	Real outX = CGeneral::GetRandomNumber() % distX + min.x;
	Real outY = CGeneral::GetRandomNumber() % distY + min.y;

	return CVector2D(outX, outY);
}
