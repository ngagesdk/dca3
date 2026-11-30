// Vector2D.h (N-Gage) - fixed-point CVector2D.
#pragma once
#include "Vector.h"

class CVector2D
{
public:
	Real x, y;
	CVector2D(void) {}
	CVector2D(Real x, Real y) : x(x), y(y) {}
	CVector2D(const CVector &v) : x(v.x), y(v.y) {}
	Real Heading(void) const { return Atan2(-x, y); }
	Real Magnitude(void) const { return CVector(x, y, 0).Magnitude2D(); }
	Wide MagnitudeSqr(void) const { return fx::Sqr(x) + fx::Sqr(y); }
	void Normalise(void) { fx::int32 z = 0; if(!fx::NormaliseRaw(x.raw, y.raw, z)) x = fx::kOne; }
	void NormaliseSafe(void) { fx::int32 z = 0; fx::NormaliseRaw(x.raw, y.raw, z); }
	const CVector2D &operator+=(CVector2D const &r) { x += r.x; y += r.y; return *this; }
	const CVector2D &operator-=(CVector2D const &r) { x -= r.x; y -= r.y; return *this; }
	const CVector2D &operator*=(Real r) { x *= r; y *= r; return *this; }
	const CVector2D &operator/=(Real r) { fx::Divisor d = fx::MakeDivisor(r.raw); x.raw = fx::DivBy(x.raw, d); y.raw = fx::DivBy(y.raw, d); return *this; }
	CVector2D operator-(const CVector2D &r) const { return CVector2D(x - r.x, y - r.y); }
	CVector2D operator+(const CVector2D &r) const { return CVector2D(x + r.x, y + r.y); }
	CVector2D operator/(Real t) const { CVector2D v = *this; v /= t; return v; }
};

inline Real DotProduct2D(const CVector2D &a, const CVector2D &b) { return fx::Dot2(a.x, b.x, a.y, b.y); }
// Wide: products of two coordinates overflow Q16.16 beyond ~181 units.
inline Wide CrossProduct2D(const CVector2D &a, const CVector2D &b) { return fx::MulWide(a.x, b.y) - fx::MulWide(a.y, b.x); }
inline Real Distance2D(const CVector2D &v, Real x, Real y) { return CVector2D(v.x - x, v.y - y).Magnitude(); }
inline Wide DistanceSqr2D(const CVector2D &v, Real x, Real y) { return fx::Sqr(v.x - x) + fx::Sqr(v.y - y); }
inline void NormalizeXY(Real &x, Real &y) { fx::int32 z = 0; if(!fx::NormaliseRaw(x.raw, y.raw, z)) x = fx::kOne; }
inline CVector2D operator*(const CVector2D &a, Real s) { return CVector2D(a.x * s, a.y * s); }
inline CVector2D operator*(Real s, const CVector2D &a) { return CVector2D(a.x * s, a.y * s); }
