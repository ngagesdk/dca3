#include "common.h"
#include "ColTriangle.h"

void
CColTriangle::Set(const CompressedVector *, uint16 a, uint16 b, uint16 c, uint8 surf, uint8 piece)
{
	this->a = a;
	this->b = b;
	this->c = c;
	this->surface = surf;
}

#if defined(VU_COLLISION) || defined(RW_DC) || defined(GTA_NGAGE)
void
CColTrianglePlane::Set(const CVector &va, const CVector &vb, const CVector &vc)
{
	CVector norm = CrossProductUnit(vc-va, vb-va);
	Real d = DotProduct(norm, va);
#ifdef GTA_NGAGE
	// same truncation as the float->int16 conversion, without forming d*128
	// (|d| can reach ~443, beyond Q16.16 once scaled)
	auto trunc = [](int32 raw, int sh) { return (int16)(raw < 0 ? -((-raw) >> sh) : raw >> sh); };
	normal.x = trunc(norm.x.raw, 4);
	normal.y = trunc(norm.y.raw, 4);
	normal.z = trunc(norm.z.raw, 4);
	dist = trunc(d.raw, 9);
#else
	normal.x = norm.x*4096.0f;
	normal.y = norm.y*4096.0f;
	normal.z = norm.z*4096.0f;
	dist = d*128.0f;
#endif

	CVector an(Abs(normal.x), Abs(normal.y), Abs(normal.z));
	// find out largest component and its direction
	if(an.x > an.y && an.x > an.z)
		dir = normal.x < 0.0f ? DIR_X_NEG : DIR_X_POS;
	else if(an.y > an.z)
		dir = normal.y < 0.0f ? DIR_Y_NEG : DIR_Y_POS;
	else
		dir = normal.z < 0.0f ? DIR_Z_NEG : DIR_Z_POS;
}
#else
void
CColTrianglePlane::Set(const CVector &va, const CVector &vb, const CVector &vc)
{
	normal = CrossProductUnit(vc-va, vb-va);
	dist = DotProduct(normal, va);
	CVector an(Abs(normal.x), Abs(normal.y), Abs(normal.z));
	// find out largest component and its direction
	if(an.x > an.y && an.x > an.z)
		dir = normal.x < 0.0f ? DIR_X_NEG : DIR_X_POS;
	else if(an.y > an.z)
		dir = normal.y < 0.0f ? DIR_Y_NEG : DIR_Y_POS;
	else
		dir = normal.z < 0.0f ? DIR_Z_NEG : DIR_Z_POS;
}
#endif