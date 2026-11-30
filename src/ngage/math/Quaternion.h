// Quaternion.h (N-Gage) - fixed-point CQuaternion (unit quaternions only).
#pragma once
#include "Vector.h"

class CQuaternion
{
public:
	Real x, y, z, w;
	CQuaternion(void) {}
	CQuaternion(Real x, Real y, Real z, Real w) : x(x), y(y), z(z), w(w) {}
	Real MagnitudeSqr(void) const { return x * x + y * y + z * z + w * w; }
	Real Magnitude(void) const { return Sqrt(MagnitudeSqr()); }
	void Normalise(void);
	void Multiply(const CQuaternion &q1, const CQuaternion &q2);
	void Invert(void) { x = -x; y = -y; z = -z; }   // conjugate
	const CQuaternion &operator+=(CQuaternion const &r) { x += r.x; y += r.y; z += r.z; w += r.w; return *this; }
	const CQuaternion &operator-=(CQuaternion const &r) { x -= r.x; y -= r.y; z -= r.z; w -= r.w; return *this; }
	const CQuaternion &operator*=(Real r) { x *= r; y *= r; z *= r; w *= r; return *this; }
	const CQuaternion &operator/=(Real r) { fx::Divisor d = fx::MakeDivisor(r.raw); x.raw = fx::DivBy(x.raw, d); y.raw = fx::DivBy(y.raw, d); z.raw = fx::DivBy(z.raw, d); w.raw = fx::DivBy(w.raw, d); return *this; }
	CQuaternion operator-() const { return CQuaternion(-x, -y, -z, -w); }
	void Slerp(const CQuaternion &q1, const CQuaternion &q2, Real theta, Real invSin, Real t);
	void Get(RwV3d *axis, Real *angle);
	void Set(RwV3d *axis, Real angle);
	void Get(RwMatrix *matrix);
	void Set(const RwMatrix &matrix);
	void Set(Real f1, Real f2, Real f3);
	void Get(Real *f1, Real *f2, Real *f3);
};

inline Real DotProduct(const CQuaternion &a, const CQuaternion &b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
inline CQuaternion operator+(const CQuaternion &a, const CQuaternion &b) { return CQuaternion(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
inline CQuaternion operator-(const CQuaternion &a, const CQuaternion &b) { return CQuaternion(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
inline CQuaternion operator*(const CQuaternion &a, Real s) { return CQuaternion(a.x * s, a.y * s, a.z * s, a.w * s); }
inline CQuaternion operator*(Real s, const CQuaternion &a) { return a * s; }
inline CQuaternion operator/(const CQuaternion &a, Real s) { CQuaternion q = a; q /= s; return q; }
