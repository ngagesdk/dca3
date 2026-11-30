// Vector.cpp (N-Gage)
#include "Matrix.h"

CVector CrossProduct(const CVector &a, const CVector &b)
{
	return CVector(fx::Dot2(a.y, b.z, -a.z, b.y), fx::Dot2(a.z, b.x, -a.x, b.z), fx::Dot2(a.x, b.y, -a.y, b.x));
}
CVector Multiply3x3(const CMatrix &m, const CVector &v)
{
	return CVector(fx::Dot3(m.rx, v.x, m.fx, v.y, m.ux, v.z),
	               fx::Dot3(m.ry, v.x, m.fy, v.y, m.uy, v.z),
	               fx::Dot3(m.rz, v.x, m.fz, v.y, m.uz, v.z));
}
CVector Multiply3x3(const CVector &v, const CMatrix &m)
{
	return CVector(fx::Dot3(m.rx, v.x, m.ry, v.y, m.rz, v.z),
	               fx::Dot3(m.fx, v.x, m.fy, v.y, m.fz, v.z),
	               fx::Dot3(m.ux, v.x, m.uy, v.y, m.uz, v.z));
}
// position folded into the accumulator: one shift per component
CVector operator*(const CMatrix &m, const CVector &v)
{
	fx::int64 x = (fx::int64)m.rx.raw * v.x.raw + (fx::int64)m.fx.raw * v.y.raw + (fx::int64)m.ux.raw * v.z.raw + ((fx::int64)m.px.raw << 16);
	fx::int64 y = (fx::int64)m.ry.raw * v.x.raw + (fx::int64)m.fy.raw * v.y.raw + (fx::int64)m.uy.raw * v.z.raw + ((fx::int64)m.py.raw << 16);
	fx::int64 z = (fx::int64)m.rz.raw * v.x.raw + (fx::int64)m.fz.raw * v.y.raw + (fx::int64)m.uz.raw * v.z.raw + ((fx::int64)m.pz.raw << 16);
	return CVector(Real::FromRaw((fx::int32)(x >> 16)), Real::FromRaw((fx::int32)(y >> 16)), Real::FromRaw((fx::int32)(z >> 16)));
}

CVector CrossProductUnit(const CVector &a, const CVector &b)
{
	fx::int64 c[3] = {
		(fx::int64)a.y.raw * b.z.raw - (fx::int64)a.z.raw * b.y.raw,
		(fx::int64)a.z.raw * b.x.raw - (fx::int64)a.x.raw * b.z.raw,
		(fx::int64)a.x.raw * b.y.raw - (fx::int64)a.y.raw * b.x.raw };
	fx::uint64 m = 0;
	for(int i = 0; i < 3; i++) { fx::uint64 u = c[i] < 0 ? (fx::uint64)-c[i] : (fx::uint64)c[i]; if(u > m) m = u; }
	int s = 64 - fx::Clz64(m) - 30;            // largest component < 2^30
	fx::int32 v[3];
	for(int i = 0; i < 3; i++) v[i] = (fx::int32)(s > 0 ? c[i] >> s : c[i]);
	if(!fx::NormaliseRaw(v[0], v[1], v[2])) return CVector(fx::kOne, 0, 0);
	return CVector(Real::FromRaw(v[0]), Real::FromRaw(v[1]), Real::FromRaw(v[2]));
}
