// Quaternion.cpp (N-Gage) - fixed-point quaternion maths.
#include "Quaternion.h"

void CQuaternion::Normalise(void)
{
	Real m = MagnitudeSqr();
	if(m.raw == 0) { x = y = z = 0; w = 1; return; }
	Real r = RecipSqrt(m);
	x *= r; y *= r; z *= r; w *= r;
}

void CQuaternion::Multiply(const CQuaternion &a, const CQuaternion &b)
{
	Real nx = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
	Real ny = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
	Real nz = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;
	Real nw = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
	x = nx; y = ny; z = nz; w = nw;
}

// theta = angle between q1 and q2, invSin = 1/sin(theta), precomputed by the
// caller (the animation code caches both per keyframe pair).
void CQuaternion::Slerp(const CQuaternion &q1, const CQuaternion &q2, Real theta, Real invSin, Real t)
{
	if(theta.raw == 0) { *this = q2; return; }
	Real a = Sin((fx::kOne - t) * theta) * invSin;
	Real b = Sin(t * theta) * invSin;
	*this = q1 * a + q2 * b;
}

void CQuaternion::Get(RwV3d *axis, Real *angle)
{
	Real s2 = fx::kOne - w * w;               // sin^2(angle/2)
	*angle = Acos(w) * 2;
	if(s2.raw <= 0) { axis->x = 1; axis->y = 0; axis->z = 0; return; }
	Real r = RecipSqrt(s2);
	axis->x = x * r; axis->y = y * r; axis->z = z * r;
}

void CQuaternion::Set(RwV3d *axis, Real angle)
{
	fx::SinCosPair sc = SinCos(angle / 2);
	x = axis->x * sc.first; y = axis->y * sc.first; z = axis->z * sc.first;
	w = sc.second;
}

// Unit quaternion -> rotation (RW row layout: right, up, at).
void CQuaternion::Get(RwMatrix *m)
{
	Real x2 = x * 2, y2 = y * 2, z2 = z * 2;
	Real xx = x * x2, yy = y * y2, zz = z * z2;
	Real xy = x * y2, xz = x * z2, yz = y * z2;
	Real wx = w * x2, wy = w * y2, wz = w * z2;
	m->right.x = fx::kOne - (yy + zz); m->right.y = xy + wz;             m->right.z = xz - wy;
	m->up.x    = xy - wz;              m->up.y    = fx::kOne - (xx + zz); m->up.z    = yz + wx;
	m->at.x    = xz + wy;              m->at.y    = yz - wx;              m->at.z    = fx::kOne - (xx + yy);
	m->pos.x = 0; m->pos.y = 0; m->pos.z = 0;
	m->flags = rwMATRIXTYPEORTHONORMAL;
}

// Rotation -> quaternion (Shepperd's method: pick the largest diagonal term
// so the square root argument never goes near zero).
void CQuaternion::Set(const RwMatrix &m)
{
	Real tr = m.right.x + m.up.y + m.at.z;
	if(tr > 0) {
		Real s = Sqrt(tr + fx::kOne);
		w = s / 2;
		Real r = fx::kHalf / s;
		x = (m.up.z - m.at.y) * r;
		y = (m.at.x - m.right.z) * r;
		z = (m.right.y - m.up.x) * r;
	} else if(m.right.x >= m.up.y && m.right.x >= m.at.z) {
		Real s = Sqrt(fx::kOne + m.right.x - m.up.y - m.at.z);
		x = s / 2;
		Real r = fx::kHalf / s;
		y = (m.right.y + m.up.x) * r;
		z = (m.at.x + m.right.z) * r;
		w = (m.up.z - m.at.y) * r;
	} else if(m.up.y >= m.at.z) {
		Real s = Sqrt(fx::kOne + m.up.y - m.right.x - m.at.z);
		y = s / 2;
		Real r = fx::kHalf / s;
		x = (m.right.y + m.up.x) * r;
		z = (m.up.z + m.at.y) * r;
		w = (m.at.x - m.right.z) * r;
	} else {
		Real s = Sqrt(fx::kOne + m.at.z - m.right.x - m.up.y);
		z = s / 2;
		Real r = fx::kHalf / s;
		x = (m.at.x + m.right.z) * r;
		y = (m.up.z + m.at.y) * r;
		w = (m.right.y - m.up.x) * r;
	}
}

// Euler angles, half-angle product form with the engine's sign convention.
void CQuaternion::Set(Real f1, Real f2, Real f3)
{
	fx::SinCosPair a = SinCos(f1 / 2), b = SinCos(f2 / 2), c = SinCos(f3 / 2);
	Real s1 = a.first, c1 = a.second, s2 = b.first, c2 = b.second, s3 = c.first, c3 = c.second;
	x = c1 * c2 * s3 - s1 * s2 * c3;
	y = s1 * c2 * c3 + c1 * s2 * s3;
	z = c1 * s2 * c3 - s1 * c2 * s3;
	w = c1 * c2 * c3 + s1 * s2 * s3;
}

static inline Real WrapPositive(Real a) { return a < 0 ? a + fx::kTwoPi : a; }

void CQuaternion::Get(Real *f1, Real *f2, Real *f3)
{
	RwMatrix m;
	Get(&m);
	*f3 = WrapPositive(Atan2(m.right.y, m.up.y));
	fx::SinCosPair sc = SinCos(*f3);
	*f1 = WrapPositive(Atan2(-m.at.y, sc.first * m.right.y + sc.second * m.up.y));
	*f2 = WrapPositive(Atan2(-(m.right.z * sc.second - m.up.z * sc.first), m.right.x * sc.second - m.up.x * sc.first));
}
