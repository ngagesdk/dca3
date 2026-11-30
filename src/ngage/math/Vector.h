// Vector.h (N-Gage) - fixed-point CVector with the original interface.
// MagnitudeSqr* return Wide (int64) because squared world distances
// overflow Q16.16; Magnitude* are computed exactly from 64-bit sums.
#pragma once
#include "maths.h"

class CMatrix;

class CVector : public RwV3d
{
public:
	CVector(void) {}
	CVector(Real x, Real y, Real z) { this->x = x; this->y = y; this->z = z; }
	CVector(const RwV3d &v) { x = v.x; y = v.y; z = v.z; }

	Real Heading(void) const { return Atan2(-x, y); }
	Real Magnitude(void) const {
		return Real::FromRaw((fx::int32)fx::IsqrtU64((fx::uint64)((fx::int64)x.raw * x.raw) +
			(fx::uint64)((fx::int64)y.raw * y.raw) + (fx::uint64)((fx::int64)z.raw * z.raw)));
	}
	Real Magnitude2D(void) const {
		return Real::FromRaw((fx::int32)fx::IsqrtU64((fx::uint64)((fx::int64)x.raw * x.raw) +
			(fx::uint64)((fx::int64)y.raw * y.raw)));
	}
	Wide MagnitudeSqr(void) const { return fx::Sqr(x) + fx::Sqr(y) + fx::Sqr(z); }
	Wide MagnitudeSqr2D(void) const { return fx::Sqr(x) + fx::Sqr(y); }

	void Normalise(void) { if(!fx::NormaliseRaw(x.raw, y.raw, z.raw)) x = fx::kOne; }
	void Normalise2D(void) { fx::int32 zz = 0; if(!fx::NormaliseRaw(x.raw, y.raw, zz)) x = fx::kOne; }
	void NormaliseSafe(void) { fx::NormaliseRaw(x.raw, y.raw, z.raw); }

	const CVector &operator+=(CVector const &r) { x += r.x; y += r.y; z += r.z; return *this; }
	const CVector &operator-=(CVector const &r) { x -= r.x; y -= r.y; z -= r.z; return *this; }
	const CVector &operator*=(Real r) { x *= r; y *= r; z *= r; return *this; }
	const CVector &operator/=(Real r) { fx::Divisor d = fx::MakeDivisor(r.raw); x.raw = fx::DivBy(x.raw, d); y.raw = fx::DivBy(y.raw, d); z.raw = fx::DivBy(z.raw, d); return *this; }
	CVector operator-() const { return CVector(-x, -y, -z); }
	bool operator==(CVector const &r) const { return x == r.x && y == r.y && z == r.z; }
	bool operator!=(CVector const &r) const { return !(*this == r); }
	bool IsZero(void) const { return x.raw == 0 && y.raw == 0 && z.raw == 0; }
};

inline CVector operator+(const CVector &a, const CVector &b) { return CVector(a.x + b.x, a.y + b.y, a.z + b.z); }
inline CVector operator-(const CVector &a, const CVector &b) { return CVector(a.x - b.x, a.y - b.y, a.z - b.z); }
inline CVector operator*(const CVector &a, Real s) { return CVector(a.x * s, a.y * s, a.z * s); }
inline CVector operator*(Real s, const CVector &a) { return CVector(a.x * s, a.y * s, a.z * s); }
inline CVector operator/(const CVector &a, Real s) { CVector v = a; v /= s; return v; }

// Directions: result fits Real. Positions: use DotProductWide.
FX_INLINE Real DotProduct(const CVector &a, const CVector &b) { return fx::Dot3(a.x, b.x, a.y, b.y, a.z, b.z); }
FX_INLINE Wide DotProductWide(const CVector &a, const CVector &b) {
	return fx::MulWide(a.x, b.x) + fx::MulWide(a.y, b.y) + fx::MulWide(a.z, b.z);
}
CVector CrossProduct(const CVector &a, const CVector &b);
// normalise(a x b) computed from the exact 64-bit cross product, so long
// edges (plane normals of big collision triangles) do not overflow.
// A zero result becomes (1,0,0), as CVector::Normalise does.
CVector CrossProductUnit(const CVector &a, const CVector &b);
inline Real Distance(const CVector &a, const CVector &b) { return (b - a).Magnitude(); }
inline Wide DistanceSqr(const CVector &a, const CVector &b) { return (b - a).MagnitudeSqr(); }
inline Real Distance2D(const CVector &a, const CVector &b) { return (b - a).Magnitude2D(); }

CVector Multiply3x3(const CMatrix &mat, const CVector &vec);
CVector Multiply3x3(const CVector &vec, const CMatrix &mat);
CVector operator*(const CMatrix &mat, const CVector &vec);
