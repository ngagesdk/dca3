// Host test for the N-Gage fixed-point math layer (src/ngage/math).
#include "Matrix.h"
#include "Quaternion.h"
#include "Rect.h"
#include "VuVector.h"
#include <cmath>
#include <cstdio>
static int g_traps = 0;
void fx::OverflowTrap(const char *w) { if(g_traps++ < 5) printf("  overflow trap: %s\n", w); }
static double D(Real r) { return r.raw / 65536.0; }
static Real R(double d) { return Real::FromRaw((fx::int32)llround(d * 65536.0)); }
static int fails = 0;
static void check(const char *n, double err, double tol) {
	printf("%-28s err %.2e tol %.0e %s\n", n, err, tol, err <= tol ? "ok" : "FAIL"); if(err > tol) fails++;
}
int main() {
	double e = 0;
	// SetRotate * Invert == identity, positions up to +-2000 (Liberty City extent)
	for(int i = 0; i < 400; i++) {
		CMatrix m; m.SetRotate(R(i * 0.37), R(i * 0.11 - 3), R(i * 0.73));
		m.GetPosition() = CVector(R(i * 9.7 - 1900), R(1500 - i * 7.3), R(i * 0.3));
		CMatrix id = Invert(m) * m;
		for(int r = 0; r < 3; r++) for(int c = 0; c < 3; c++) e = fmax(e, fabs(D(id.F(r, c)) - (r == c)));
		for(int c = 0; c < 3; c++) e = fmax(e, fabs(D(id.F(3, c))) / 2000);
	}
	check("invert*m == I", e, 5e-4);
	// quaternion -> matrix -> quaternion
	e = 0;
	for(int i = 0; i < 400; i++) {
		CQuaternion q; q.Set(R(i * 0.05), R(i * 0.031), R(i * 0.017)); q.Normalise();
		RwMatrix m; q.Get(&m); CQuaternion q2; q2.Set(m);
		double s = D(DotProduct(q, q2)) < 0 ? -1 : 1;
		e = fmax(e, fabs(D(q.x) - s * D(q2.x)) + fabs(D(q.w) - s * D(q2.w)));
	}
	check("quat->mat->quat", e, 5e-4);
	// matrix built from quaternion stays orthonormal
	e = 0;
	for(int i = 0; i < 200; i++) {
		CQuaternion q; q.Set(R(i * 0.09), R(1 - i * 0.02), R(i * 0.04)); q.Normalise();
		RwMatrix rm; q.Get(&rm); CMatrix m(&rm);
		e = fmax(e, fabs(D(DotProduct(m.GetRight(), m.GetForward()))));
		e = fmax(e, fabs(D(m.GetUp().Magnitude()) - 1));
	}
	check("quat matrix orthonormal", e, 5e-4);
	// slerp halfway between identity and 90deg about Z
	{
		CQuaternion a(0, 0, 0, 1), b; RwV3d ax = {0, 0, 1}; b.Set(&ax, fx::kHalfPi);
		Real th = Acos(DotProduct(a, b)); CQuaternion h; h.Slerp(a, b, th, fx::kOne / Sin(th), fx::kHalf);
		RwV3d ax2; Real ang; h.Get(&ax2, &ang);
		check("slerp 0.5 of 90deg", fabs(D(ang) - M_PI / 4), 2e-3);
	}
	// normalise: tiny, huge, and zero vectors
	e = 0;
	double cases[][3] = {{0.0003, 0.0002, -0.0001}, {1500, -2000, 30}, {3, 4, 0}, {-0.01, 0, 0.02}};
	for(auto &c : cases) { CVector v(R(c[0]), R(c[1]), R(c[2])); v.Normalise(); e = fmax(e, fabs(D(v.Magnitude()) - 1)); }
	check("normalise tiny/huge", e, 1e-4);
	{ CVector z(0, 0, 0); z.Normalise(); check("normalise zero -> (1,0,0)", fabs(D(z.x) - 1), 0); }
	// magnitudes beyond Real^2: (1500,-2000,30)
	{ CVector v(1500, -2000, 30); check("magnitude 2500", fabs(D(v.Magnitude()) - sqrt(1500.0*1500 + 2000.0*2000 + 900)), 1e-3);
	  check("magnitudeSqr as Wide", fabs((v.MagnitudeSqr().raw >> 32) - 6250900.0), 0);
	  check("MagSqr < 2600^2 compare", (v.MagnitudeSqr() < fx::Sqr(Real(2600))) ? 0 : 1, 0); }
	// mixed Wide/Real expression forms that the port relies on
	{ CVector v(R(0.05), 0, 0); bool small = v.MagnitudeSqr() < 0.01f; Wide w4 = v.MagnitudeSqr() * 4; Real n = v.MagnitudeSqr();
	  check("Wide vs literal/int forms", (small && (w4.raw == v.MagnitudeSqr().raw * 4) && n.raw > 0) ? 0 : 1, 0); }
	// Euler Set/Get vs a double-precision reference of the same formulas.
	// (The engine's pair is not an exact inverse; we match behaviour, not ideal maths.)
	e = 0;
	for(int i = 1; i < 60; i++) {
		double f1 = 0.1 * i, f2 = 0.05 * i, f3 = 0.02 * i;
		double c1 = cos(f1/2), c2 = cos(f2/2), c3 = cos(f3/2), s1 = sin(f1/2), s2 = sin(f2/2), s3 = sin(f3/2);
		double rq[4] = {c1*c2*s3 - s1*s2*c3, s1*c2*c3 + c1*s2*s3, c1*s2*c3 - s1*c2*s3, c1*c2*c3 + s1*s2*s3};
		CQuaternion q; q.Set(R(f1), R(f2), R(f3));
		e = fmax(e, fabs(D(q.x) - rq[0]) + fabs(D(q.y) - rq[1]) + fabs(D(q.z) - rq[2]) + fabs(D(q.w) - rq[3]));
		// Get(): reference built from the reference quaternion
		double x = rq[0], y = rq[1], z = rq[2], w = rq[3];
		double ry = 2*(x*y + w*z), uy = 1 - 2*(x*x + z*z), ay = 2*(y*z - w*x);
		double rx = 1 - 2*(y*y + z*z), rz = 2*(x*z - w*y), ux = 2*(x*y - w*z), uz = 2*(y*z + w*x);
		double g3 = atan2(ry, uy); double sn = sin(g3), cs = cos(g3);
		double g1 = atan2(-ay, sn*ry + cs*uy), g2 = atan2(-(rz*cs - uz*sn), rx*cs - ux*sn);
		auto wrap = [](double a) { return a < 0 ? a + 2*M_PI : a; };
		Real a1, a2, a3; q.Get(&a1, &a2, &a3);
		auto adiff = [](double a, double b) { double d = fabs(a - b); return fmin(d, 2*M_PI - d); };
		e = fmax(e, adiff(D(a1), wrap(g1)) + adiff(D(a2), wrap(g2)) + adiff(D(a3), wrap(g3)));
	}
	check("euler Set/Get vs reference", e, 2e-3);
	// compressed matrix
	{ CMatrix m; m.SetRotate(R(0.3), R(0.2), R(1.1)); m.GetPosition() = CVector(100, -50, 12);
	  CCompressedMatrix c; c.CompressFromFullMatrix(m); CMatrix m2; c.DecompressIntoFullMatrix(m2);
	  check("compressed matrix", fabs(D(DotProduct(m.GetUp(), m2.GetUp())) - 1), 2e-3); }
	// vector / scalar keeps DivRaw precision even for large divisors
	{ double e2 = 0;
	  for(int i = 1; i < 300; i++) { double dv = i * 1.7; CVector v(R(123.456), R(-77.7), R(0.01)); CVector q = v / R(dv);
	    double rx = D(R(123.456)) / D(R(dv)), ry = D(R(-77.7)) / D(R(dv));
	    e2 = fmax(e2, fmax(fabs(D(q.x) - rx) / fmax(fabs(rx), 1), fabs(D(q.y) - ry) / fmax(fabs(ry), 1))); }
	  check("vector / scalar, relative error", e2, 1.5e-5); }   // = DivRaw (one Newton step)
	// Wide / Wide ratio (dot/lensq of world-size vectors)
	{ double e2 = 0;
	  for(int i = 1; i < 300; i++) { double a = (i * 7919 % 4001) * 1000.5 - 2e6, b = 1 + i * 13337.25;
	    Wide wa = Wide::FromRaw((fx::int64)llround(a * 65536)), wb = Wide::FromRaw((fx::int64)llround(b * 65536));
	    double ref = a / b; if(fabs(ref) > 30000) continue;
	    e2 = fmax(e2, fabs(D(Ratio(wa, wb)) - ref) / fmax(1, fabs(ref))); }
	  check("Ratio(Wide, Wide)", e2, 3e-5); }
	// unit cross product of long edges (would overflow as Real products)
	{ CVector a(R(230.5), R(-180.25), R(12)), b(R(-150), R(210.75), R(-3.5)); CVector n = CrossProductUnit(a, b);
	  double cx = 230.5 * 210.75 * 0 + (-180.25 * -3.5 - 12 * 210.75), cy = 12 * -150 - 230.5 * -3.5, cz = 230.5 * 210.75 - -180.25 * -150;
	  double l = sqrt(cx * cx + cy * cy + cz * cz);
	  check("CrossProductUnit, 230-unit edges", fabs(D(n.x) - cx / l) + fabs(D(n.y) - cy / l) + fabs(D(n.z) - cz / l), 1e-4);
	  CVector2D p(R(230.5), R(-180.25)), q(R(-150), R(210.75));
	  check("CrossProduct2D as Wide", fabs((CrossProduct2D(p, q).raw / 4294967296.0) - (230.5 * 210.75 - -180.25 * -150)), 1e-3); }
	CRect rc; rc.ContainPoint(CVector(10, 20, 0)); rc.ContainPoint(CVector(-5, 3, 0));
	check("rect contain", fabs(D(rc.GetWidth()) - 15) + fabs(D(rc.GetHeight()) - 17), 0);
	printf("overflow traps: %d\n", g_traps); if(g_traps) fails++;
	printf(fails ? "FAILED %d\n" : "ALL PASS\n", fails);
	return fails != 0;
}
