// Collision primitives, built twice from the same engine sources:
//   fixed point (GTA_NGAGE, src/ngage math)  and  float (the Dreamcast/PC types).
// Both binaries print the same deterministic cases; compare_collision.py
// checks the fixed results against the float ones and against a double
// reference computed here. Build and run: tests/ngage/run_collision_test.sh
#include "common.h"
#include "Collision.h"
#include <cstdio>
#include <cmath>
#include <cstdint>
#undef printf   // common.h compiles printf out

#ifdef GTA_NGAGE
static int g_traps = 0;
void fx::OverflowTrap(const char *w) { if(g_traps++ < 5) fprintf(stderr, "overflow trap: %s\n", w); }
static Real R(double d) { return Real::FromRaw((fx::int32)llround(d * 65536.0)); }
static double D(Real r) { return r.raw / 65536.0; }
static double DW(Wide w) { return w.raw / 4294967296.0; }
#else
static int g_traps = 0;
static Real R(double d) { return (float)d; }
static double D(Real r) { return r; }
static double DW(Wide w) { return w; }
#endif
static uint32_t g_seed = 987654321u;
static double rnd(double a, double b) { g_seed = g_seed * 1664525u + 1013904223u; return a + (b - a) * ((g_seed >> 8) / 16777216.0); }
static CVector V(double x, double y, double z) { return CVector(R(x), R(y), R(z)); }
static double q16(double d) { return llround(d * 65536.0) / 65536.0; }   // inputs on the Q16.16 grid in both builds

struct DV { double x, y, z; };
static DV dv(const CVector &v) { return { D(v.x), D(v.y), D(v.z) }; }
static DV dsub(DV a, DV b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static double ddot(DV a, DV b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static DV dcross(DV a, DV b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }

// distance from p to triangle abc (double precision reference)
static double SegDist(DV p, DV a, DV b) {
	DV ab = dsub(b, a); double t = ddot(dsub(p, a), ab) / ddot(ab, ab); t = t < 0 ? 0 : t > 1 ? 1 : t;
	DV c = { a.x + ab.x * t - p.x, a.y + ab.y * t - p.y, a.z + ab.z * t - p.z }; return sqrt(ddot(c, c));
}
static double TriDist(DV p, DV a, DV b, DV c) {
	DV n = dcross(dsub(b, a), dsub(c, a)); double nl = sqrt(ddot(n, n)); n = { n.x / nl, n.y / nl, n.z / nl };
	double h = ddot(n, dsub(p, a));
	DV q = { p.x - n.x * h, p.y - n.y * h, p.z - n.z * h };
	double s1 = ddot(dcross(dsub(b, a), dsub(q, a)), n), s2 = ddot(dcross(dsub(c, b), dsub(q, b)), n), s3 = ddot(dcross(dsub(a, c), dsub(q, c)), n);
	if((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0)) return fabs(h);
	return fmin(SegDist(p, a, b), fmin(SegDist(p, b, c), SegDist(p, c, a)));
}

int main()
{
	// 1. line vs sphere: model-space lines and long (world-length) lines
	for(int i = 0; i < 3000; i++) {
		double span = (i % 3 == 0) ? 3000 : 300;
		CColLine line; line.Set(V(q16(rnd(-span, span)), q16(rnd(-span, span)), q16(rnd(-50, 50))),
		                        V(q16(rnd(-span, span)), q16(rnd(-span, span)), q16(rnd(-50, 50))));
		// put the sphere near the line so a good share of cases hit
		double t0 = rnd(-0.2, 1.2);
		DV p0 = dv(line.p0), p1 = dv(line.p1);
		CColSphere s; s.Set(R(q16(rnd(0.3, 30))), V(q16(p0.x + (p1.x - p0.x) * t0 + rnd(-20, 20)), q16(p0.y + (p1.y - p0.y) * t0 + rnd(-20, 20)), q16(p0.z + (p1.z - p0.z) * t0 + rnd(-20, 20))));
		bool hit = CCollision::TestLineSphere(line, s);
		CColPoint cp; Real md = R(1.0);
		bool phit = CCollision::ProcessLineSphere(line, s, cp, md);
		// double reference (original quadratic)
		DV d = dsub(p1, p0), c = dsub(dv(s.center), p0);
		double a = ddot(d, d), b = ddot(d, c), r = D(s.radius), cc = ddot(c, c) - r * r;
		double disc = b * b - a * cc, tref = disc >= 0 ? (b - sqrt(disc)) / a : -1;
		bool refhit = disc >= 0 && tref >= 0 && tref <= 1;
		double margin = disc >= 0 ? sqrt(disc) / a : 0;   // distance in t to the tangent case
		printf("LS %d %d %d %.6f %d %.6f %.6g\n", i, hit, phit, phit ? D(md) : -1.0, refhit, tref, fmin(fabs(tref), fmin(fabs(tref - 1), margin)));
	}
	// 2. line vs box
	for(int i = 0; i < 2000; i++) {
		CColBox box; double cx = rnd(-200, 200), cy = rnd(-200, 200), cz = rnd(-20, 20);
		box.Set(V(q16(cx - rnd(0.5, 40)), q16(cy - rnd(0.5, 40)), q16(cz - rnd(0.5, 10))), V(q16(cx + rnd(0.5, 40)), q16(cy + rnd(0.5, 40)), q16(cz + rnd(0.5, 10))));
		CColLine line; line.Set(V(q16(cx + rnd(-300, 300)), q16(cy + rnd(-300, 300)), q16(cz + rnd(-30, 30))), V(q16(cx + rnd(-300, 300)), q16(cy + rnd(-300, 300)), q16(cz + rnd(-30, 30))));
		bool hit = CCollision::TestLineBox(line, box);
		CColPoint cp; Real md = R(1.0);
		bool phit = CCollision::ProcessLineBox(line, box, cp, md);
		printf("LB %d %d %d %.6f %.4f %.4f %.4f\n", i, hit, phit, phit ? D(md) : -1.0, D(cp.point.x) * phit, D(cp.point.y) * phit, D(cp.point.z) * phit);
	}
	// 3. line vs triangle (compressed vertices; 240-unit edges: products overflow Q16.16)
	for(int i = 0; i < 3000; i++) {
		CompressedVector vtx[3];
		// keep plane distances below 256: CColTrianglePlane stores dist*128 in an int16
		double sz = (i % 2) ? 120 : 20, cx = rnd(-140 + sz, 140 - sz), cy = rnd(-140 + sz, 140 - sz), cz = rnd(-30, 30);
		for(int k = 0; k < 3; k++) vtx[k].SetFixed((int16)llround((cx + rnd(-sz, sz)) * 128), (int16)llround((cy + rnd(-sz, sz)) * 128), (int16)llround((cz + rnd(-sz / 4, sz / 4)) * 128));
		CColTriangle tri; tri.Set(vtx, 0, 1, 2, 0, 0);
		CColTrianglePlane pl; pl.Set(vtx, tri);
		DV a = { vtx[0].x / 128.0, vtx[0].y / 128.0, vtx[0].z / 128.0 }, b = { vtx[1].x / 128.0, vtx[1].y / 128.0, vtx[1].z / 128.0 }, c = { vtx[2].x / 128.0, vtx[2].y / 128.0, vtx[2].z / 128.0 };
		// aim the line at a random point of the triangle's plane neighbourhood
		double u = rnd(-0.2, 1), v = rnd(-0.2, 1 - u);
		DV tgt = { a.x + (b.x - a.x) * u + (c.x - a.x) * v, a.y + (b.y - a.y) * u + (c.y - a.y) * v, a.z + (b.z - a.z) * u + (c.z - a.z) * v };
		double len = (i % 3 == 0) ? 1500 : 60;
		DV dir = { rnd(-1, 1), rnd(-1, 1), rnd(-1, 1) };
		double tt = rnd(0.05, 0.95);
		CColLine line; line.Set(V(q16(tgt.x - dir.x * len * tt), q16(tgt.y - dir.y * len * tt), q16(tgt.z - dir.z * len * tt)),
		                        V(q16(tgt.x + dir.x * len * (1 - tt)), q16(tgt.y + dir.y * len * (1 - tt)), q16(tgt.z + dir.z * len * (1 - tt))));
		bool hit = CCollision::TestLineTriangle(line, vtx, tri, pl);
		CColPoint cp; Real md = R(1.0);
		bool phit = CCollision::ProcessLineTriangle(line, vtx, tri, pl, cp, md);
		// reference: barycentric with exact vertices; inside if u,v >= 0, u+v <= 1
		DV n = dcross(dsub(c, a), dsub(b, a)); double nl = sqrt(ddot(n, n));
		DV p0 = dv(line.p0), p1 = dv(line.p1), d = dsub(p1, p0);
		double den = ddot(n, d), tref = den != 0 ? ddot(n, dsub(a, p0)) / den : -1;
		bool refhit = tref >= 0 && tref <= 1 && u >= 0 && v >= 0 && u + v <= 1;
		// distance of the aim point to the triangle edge, in units (for tolerance)
		double e1 = u * sqrt(ddot(dsub(b, a), dsub(b, a))), e2 = v * sqrt(ddot(dsub(c, a), dsub(c, a))), e3 = (1 - u - v) * nl / fmax(1e-9, sqrt(ddot(dsub(c, b), dsub(c, b))));
		(void)e3;
		double edge = fmin(fabs(e1), fmin(fabs(e2), fabs((1 - u - v)) * 100));
		printf("LT %d %d %d %.6f %d %.6f %.6g %.6g\n", i, hit, phit, phit ? D(md) : -1.0, refhit, tref, edge, fmin(fabs(tref), fabs(tref - 1)) * len);
	}
	// 4. sphere vs triangle
	for(int i = 0; i < 3000; i++) {
		CompressedVector vtx[3];
		double sz = (i % 2) ? 120 : 15, cx = rnd(-140 + sz, 140 - sz), cy = rnd(-140 + sz, 140 - sz), cz = rnd(-30, 30);
		for(int k = 0; k < 3; k++) vtx[k].SetFixed((int16)llround((cx + rnd(-sz, sz)) * 128), (int16)llround((cy + rnd(-sz, sz)) * 128), (int16)llround((cz + rnd(-sz / 4, sz / 4)) * 128));
		CColTriangle tri; tri.Set(vtx, 0, 1, 2, 0, 0);
		CColTrianglePlane pl; pl.Set(vtx, tri);
		CColSphere s; s.Set(R(q16(rnd(0.3, 8))), V(q16(cx + rnd(-sz, sz)), q16(cy + rnd(-sz, sz)), q16(cz + rnd(-10, 10))));
		bool hit = CCollision::TestSphereTriangle(s, vtx, tri, pl);
		CColPoint cp; Wide md = REAL_HUGE;
		bool phit = CCollision::ProcessSphereTriangle(s, vtx, tri, pl, cp, md);
		// reference: exact distance from the centre to the (uncompressed) triangle
		DV a = { vtx[0].x / 128.0, vtx[0].y / 128.0, vtx[0].z / 128.0 }, b = { vtx[1].x / 128.0, vtx[1].y / 128.0, vtx[1].z / 128.0 }, c = { vtx[2].x / 128.0, vtx[2].y / 128.0, vtx[2].z / 128.0 };
		double ref = TriDist(dv(s.center), a, b, c);
		printf("ST %d %d %d %.5f %.5f %.5f %.5f\n", i, hit, phit, phit ? D(cp.depth) : -1.0, phit ? sqrt(DW(md)) : -1.0, ref, D(s.radius));
	}
	// 5. DistToLine with world-space points (path nodes, weapons)
	for(int i = 0; i < 2000; i++) {
		CVector l0 = V(q16(rnd(-2000, 2000)), q16(rnd(-2000, 2000)), q16(rnd(0, 60))), l1 = V(q16(rnd(-2000, 2000)), q16(rnd(-2000, 2000)), q16(rnd(0, 60)));
		CVector p = V(q16(rnd(-2000, 2000)), q16(rnd(-2000, 2000)), q16(rnd(0, 60)));
		CVector cl; Real d1 = CCollision::DistToLine(&l0, &l1, &p), d2 = CCollision::DistToLine(&l0, &l1, &p, cl);
		DV a = dv(l0), b = dv(l1), q = dv(p), ab = dsub(b, a);
		double t = fmin(1, fmax(0, ddot(dsub(q, a), ab) / ddot(ab, ab)));
		DV c = { a.x + ab.x * t, a.y + ab.y * t, a.z + ab.z * t }; DV dq = dsub(q, c);
		printf("DL %d %.5f %.5f %.5f\n", i, D(d1), D(d2), sqrt(ddot(dq, dq)));
	}
	// 6. sphere vs sphere / box (model-space sizes)
	for(int i = 0; i < 2000; i++) {
		CColSphere a, b; a.Set(R(q16(rnd(0.3, 20))), V(q16(rnd(-100, 100)), q16(rnd(-100, 100)), q16(rnd(-10, 10))));
		b.Set(R(q16(rnd(0.3, 20))), V(q16(D(a.center.x) + rnd(-30, 30)), q16(D(a.center.y) + rnd(-30, 30)), q16(D(a.center.z) + rnd(-10, 10))));
		CColPoint cp; Wide md = REAL_HUGE;
		bool t = CCollision::TestSphereSphere(a, b), p = CCollision::ProcessSphereSphere(a, b, cp, md);
		CColBox box; box.Set(V(q16(D(b.center.x) - 15), q16(D(b.center.y) - 10), q16(D(b.center.z) - 3)), V(q16(D(b.center.x) + 15), q16(D(b.center.y) + 10), q16(D(b.center.z) + 3)));
		CColPoint cp2; Wide md2 = REAL_HUGE;
		bool pb = CCollision::ProcessSphereBox(a, box, cp2, md2);
		printf("SS %d %d %d %.5f %d %.5f\n", i, t, p, p ? D(cp.depth) : -1.0, pb, pb ? D(cp2.depth) : -1.0);
	}
	fprintf(stderr, "overflow traps: %d\n", g_traps);
	return 0;
}
