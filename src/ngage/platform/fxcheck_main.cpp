// fxcheck_main.cpp - first on-device milestone: proves the fixed-point core
// runs correctly on real N-Gage hardware and measures its speed.
// Writes E:\gta3fx.txt (memory card) or C:\gta3fx.txt as a fallback.
// Integer only: every check compares against integer reference values.
#include "Matrix.h"
#include "Quaternion.h"
#include "fx_render.h"
#include "fxcheck_io.h"   // no libc headers in C++ files (SDK wchar_t typedef)

static int g_fail = 0;

// Tiny string builder: no snprintf, no libc.
struct Buf {
	char s[96]; int n = 0;
	Buf &operator<<(const char *t) { while(*t && n < 94) s[n++] = *t++; s[n] = 0; return *this; }
	Buf &operator<<(long v) {
		char d[12]; int k = 0; bool neg = v < 0; unsigned long u = neg ? -v : v;
		do { d[k++] = (char)('0' + u % 10); u /= 10; } while(u);
		if(neg && n < 94) s[n++] = '-';
		while(k && n < 94) s[n++] = d[--k];
		s[n] = 0; return *this;
	}
	Buf &Pad(int w) { while(n < w && n < 94) s[n++] = ' '; s[n] = 0; return *this; }
};

static void Line(const char *name, Real got, Real want, Real tol)
{
	char a[16], b[16];
	fx::Format(a, sizeof a, got, 5);
	fx::Format(b, sizeof b, want, 5);
	bool ok = fx::Abs(got - want) <= tol;
	if(!ok) g_fail++;
	Buf l; l << name; l.Pad(15); l << a; l.Pad(32); l << " want " << b; l.Pad(54); l << (ok ? " ok\n" : " FAIL\n");
	fxio_write(l.s);
}

// Flush callback for the geometry benchmark: drop the batch. A named
// function, not a lambda: the device clang will not convert a lambda to
// the plain function pointer TriSink::flush expects.
static void DiscardTris(rd::TriSink &t) { t.count = 0; }

int main()
{
	if(!fxio_open()) return 2;
	fxio_write("gta3 fixed-point self test (Q16.16, LUT trig)\n");

	const Real tol = Real::FromRaw(4);   // ~6e-5
	Line("sin(pi/6)",  Sin(fx::kPi / 6), fx::kHalf, tol);
	Line("cos(pi/3)",  Cos(fx::kPi / 3), fx::kHalf, tol);
	Line("atan2(1,1)", Atan2(1, 1), fx::kPi / 4, tol);
	Line("sqrt(2)",    Sqrt(Real(2)), Real(1.41421356), tol);
	Line("1/sqrt(4)",  RecipSqrt(Real(4)), fx::kHalf, tol);
	Line("100/7",      Real(100) / Real(7), Real(14.2857143), tol);
	Line("0.98^2.5",   Pow(Real(0.98), Real(2.5)), Real(0.95078), Real::FromRaw(8));
	CVector v(1500, -2000, 30);
	Line("|v|",        v.Magnitude(), Real(2500.18), Real(0.01));
	CMatrix m; m.SetRotate(Real(0.3), Real(1.2), Real(-0.7)); m.GetPosition() = CVector(-1200, 800, 15);
	CMatrix id = Invert(m) * m;
	Line("inv*m [0][0]", id.rx, fx::kOne, Real::FromRaw(40));
	Line("inv*m pos.x",  id.px, fx::kZero, Real(0.05));

	// Timer resolution: smallest non-zero step of gettimeofday().
	long long res = 0;
	for(int k = 0; k < 5; k++) {
		long long a0 = fxio_us(), a1;
		while((a1 = fxio_us()) == a0) {}
		long long d = a1 - a0;
		if(res == 0 || d < res) res = d;
	}
	{ Buf b; b << "timer step " << (long)res << "us\n"; fxio_write(b.s); }

	// Benchmarks: run each kernel in batches of 1000 until >= 500 ms have
	// passed, so a coarse timer still gives ~1% accuracy. Integer reporting:
	// ns/op and CPU cycles/op at 104 MHz.
	volatile fx::int32 sink = 0;
	struct Bench { const char *name; int id; };
	const Bench benches[] = { {"(loop)", 9}, {"sin", 0}, {"sqrt", 1}, {"div", 2}, {"mat*vec", 3}, {"normalise", 4}, {"atan2", 5} };
	CVector p(1, 2, 3);
	for(const Bench &bn : benches) {
		long long t0 = fxio_us(), t1 = t0;
		long iters = 0;
		Real a = 0, s = 1, d = 3;
		while(t1 - t0 < 500000) {
			for(int i = 0; i < 1000; i++) {
				switch(bn.id) {
				case 0: sink = sink + Sin(a).raw; a += Real::FromRaw(97); break;
				case 1: sink = sink + Sqrt(s).raw; s += Real::FromRaw(1013); break;
				case 2: sink = sink + (Real(1000) / d).raw; d += Real::FromRaw(77); break;
				case 3: { CVector q = m * p; sink = sink + q.x.raw; p.x += Real::FromRaw(5); break; }
				case 4: { CVector q(a, s, d); q.Normalise(); sink = sink + q.x.raw; a += Real::FromRaw(31); break; }
				case 5: sink = sink + Atan2(a, d).raw; a += Real::FromRaw(53); break;
				case 9: sink = sink + a.raw; a += Real::FromRaw(53); break;   // overhead only
				}
			}
			iters += 1000;
			t1 = fxio_us();
		}
		long long ns = (t1 - t0) * 1000 / iters;          // ns per op
		long long cyc = (t1 - t0) * 104 / iters;           // cycles per op at 104 MHz
		Buf b; b << bn.name; b.Pad(11); b << (long)ns << " ns/op  ~" << (long)cyc << " cycles  ("
		         << iters << " iters)\n";
		fxio_write(b.s);
	}
	// Geometry front end (src/ngage/render): a 40x40-unit ground grid of
	// 441 vertices / 800 triangles, seen from a street-level camera (many
	// triangles cross the near plane and the guard band) and from above (no
	// clipping). Reports cycles per mesh, per vertex and per input triangle.
	{
		static RwV3d grid[21 * 21];
		static rd::uint16 gidx[20 * 20 * 6];
		static fx::int32 guv[21 * 21 * 2];
		static rd::VCache vcache[512];
		static rd::ScreenVertex tbuf[256 * 3];
		int n = 0;
		for(int y = 0; y <= 20; y++) for(int x = 0; x <= 20; x++) {
			grid[y * 21 + x].x = Real(x * 2 - 20); grid[y * 21 + x].y = Real(y * 2 - 20); grid[y * 21 + x].z = 0;
			guv[(y * 21 + x) * 2] = x << 15; guv[(y * 21 + x) * 2 + 1] = y << 15;
		}
		for(int y = 0; y < 20; y++) for(int x = 0; x < 20; x++) {
			rd::uint16 a = (rd::uint16)(y * 21 + x), b = (rd::uint16)(a + 1), c = (rd::uint16)(a + 21), d = (rd::uint16)(c + 1);
			gidx[n++] = a; gidx[n++] = b; gidx[n++] = d; gidx[n++] = a; gidx[n++] = d; gidx[n++] = c;
		}
		rd::Mesh mesh = { grid, guv, nullptr, 21 * 21, gidx, 800 };
		rd::TriSink ts = { tbuf, 256, 0, DiscardTris, nullptr, 0 };
		rd::Viewport vp;
		struct View { const char *name; CVector pos, front; };
		const View views[] = {
			{ "street",  CVector(0, -2, Real(1.5)), CVector(0, 1, Real(-0.6)) },
			{ "above",   CVector(0, -30, 25),       CVector(0, 1, -1) },
		};
		for(const View &vw : views) {
			rd::Camera cam; cam.Setup(vw.pos, vw.front, CVector(0, 0, 1), vp);
			rd::GeometryPipeline gp(vcache, 512);
			long long t0 = fxio_us(), t1 = t0;
			long iters = 0;
			while(t1 - t0 < 500000) {
				for(int i = 0; i < 10; i++) { ts.count = 0; gp.DrawMesh(cam, nullptr, mesh, ts, rd::kCullNone); }
				iters += 10;
				t1 = fxio_us();
			}
			long long cyc = (t1 - t0) * 104 / iters;
			const rd::Stats &st = gp.m_stats;
			Buf a; a << "geo " << vw.name; a.Pad(13); a << (long)cyc << " cyc/mesh  " << (long)(cyc / 441) << "/vert  "
			          << (long)(cyc / 800) << "/tri\n";
			fxio_write(a.s);
			Buf b; b << "   per mesh: out " << (long)(st.trisOut / iters) << " clip " << (long)(st.trisClipped / iters)
			          << " rej " << (long)(st.trisRejected / iters) << " back " << (long)(st.trisBackface / iters)
			          << " proj " << (long)(st.vertsProj / iters) << "\n";
			fxio_write(b.s);
			if(ts.dropped) { g_fail++; fxio_write("   dropped triangles: FAIL\n"); }
		}
	}
	// Subtract the (loop) line from the others for the cost of the call itself.
	Buf r; r << (g_fail ? "FAILED (" : "ALL PASS (") << (long)g_fail << " failures)\n";
	fxio_write(r.s);
	fxio_close();
	return g_fail;
}
