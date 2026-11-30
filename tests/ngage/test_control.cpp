// Control/script conversion checks (built twice by run_control_test.sh: fixed
// point and float). Prints one "name value" line per case; compare_control.py
// compares the builds.
//  * script VM: CTheScripts::ReadFloatFromScript (int16 / 16 -> exact Q16.16)
//    for every int16, ScriptIntToReal (saturates on the N-Gage)
//  * CCurves::CalcSpeedScaleFactor / CalcCurvePoint (linked from Curves.cpp)
//  * AI curve timing: scale/speed*1000 as an int (AutoPilot, CarCtrl x5),
//    position along the curve from ms (CarCtrl.h, AutoPilot), time entered
//  * bridge lift height, crusher reward, chase-record pack/unpack, road-block
//    and phone random offsets
#include "common.h"
#include "Script.h"
#include "Curves.h"
#undef printf
#include <cstdio>
#include <cmath>
#ifdef GTA_NGAGE
void fx::OverflowTrap(const char *w) { std::printf("TRAP %s\n", w); }
static double D(Real r) { return r.raw / 65536.0; }
#define R(x) (Real::FromRaw((int32)std::lround((x) * 65536.0)))
#else
static double D(float r) { return r; }
#define R(x) ((float)(x))
#endif
uint8 CTheScripts::ScriptSpace[SIZE_SCRIPT_SPACE];

static uint32 rng = 12345;
static uint32 Rand() { rng = rng * 1103515245 + 12345; return (rng >> 16) & 0x7FFF; }
static double Uni(double a, double b) { return a + (b - a) * Rand() / 32767.0; }
static double Cap(double v) { return v > 32000 ? 32000 : v; }

int main()
{
	// script float arguments: every int16
	for(int v = -32768; v <= 32767; v++) {
		CTheScripts::ScriptSpace[0] = v & 0xFF;
		CTheScripts::ScriptSpace[1] = (v >> 8) & 0xFF;
		uint32 ip = 0;
		Real r = CTheScripts::ReadFloatFromScript(&ip);
		if(ip != 2) std::printf("scmip v%d %d\n", v, ip);
		std::printf("scmfloat v%d %.7f\n", v, D(r));
	}
	// script int -> float variable conversion (float saturated to the Real range for comparison)
	int ints[] = { 0, 1, -1, 7, 100, -2500, 32767, -32768, 32768, 40000, -40000, 1000000, -1000000 };
	for(int i : ints) {
		double f = D(ScriptIntToReal(i));
		if(f > 32767.99998) f = 32767.99998;
		if(f < -32768) f = -32768;
		std::printf("int2real i%d %.4f\n", i, f);
	}
	// curves: random world positions, unit directions, progress, curve times
	for(int n = 0; n < 2000; n++) {
		double x1 = Uni(-2000, 2000), y1 = Uni(-2000, 2000);
		double len = Uni(5, 60), a1 = Uni(-3.14, 3.14), a2 = a1 + Uni(-1.6, 1.6);
		CVector p1(R(x1), R(y1), R(0.0)), p2(R(x1 + len * cos(a1 + Uni(-0.5, 0.5))), R(y1 + len * sin(a1 + Uni(-0.5, 0.5))), R(0.0));
		CVector d1(R(cos(a1)), R(sin(a1)), R(0.0)), d2(R(cos(a2)), R(sin(a2)), R(0.0));
		Real scale = CCurves::CalcSpeedScaleFactor(&p1, &p2, d1.x, d1.y, d2.x, d2.y);
		std::printf("curvescale n%d %.6f\n", n, D(scale));
		Real between = R(Uni(0, 1));
		int32 t = 300 + Rand() % 20000;
		CVector pos, dir;
		CCurves::CalcCurvePoint(&p1, &p2, &d1, &d2, between, t, &pos, &dir);
		std::printf("curvepos n%d x %.5f\n", n, D(pos.x));
		std::printf("curvepos n%d y %.5f\n", n, D(pos.y));
		// direction is u/ms over the curve; reported x curve seconds (in double) so the
		// tolerance is in units, like the scale factor that dominates its error
		std::printf("curvedir n%d x %.6f\n", n, D(dir.x) * t / 1000.0);
		std::printf("curvedir n%d y %.6f\n", n, D(dir.y) * t / 1000.0);
		// curve time in ms for traffic speeds 0.01 .. 40 (AutoPilot::ModifySpeed, CarCtrl x5)
		double sp[] = { 0.01, 0.1, 1, 3, 9, 15, 25, 40 };
		for(int s = 0; s < 8; s++) {
			Real speed = R(sp[s]);
#ifdef GTA_NGAGE
			uint32 ms = RealMulToInt(scale / speed, 1000);
#else
			uint32 ms = scale * (1000.0f / speed);
#endif
			std::printf("curvetime n%d s%d %u\n", n, s, ms);
			// time entered: (0.5 + pos) * time as uint32 (CarCtrl, FIX_BUGS form)
			Real pb = R(Uni(0, 0.5));
#ifdef GTA_NGAGE
			uint32 back = (uint32)RealMulToInt(0.5f + pb, ms);
#else
			uint32 back = (uint32)((0.5f + pb) * ms);
#endif
			if(ms < 2000000) std::printf("entered n%d s%d %u\n", n, s, back);
		}
	}
	// position along the current curve: elapsed ms / curve ms (CarCtrl.h, AutoPilot)
	uint32 el[] = { 0, 1, 250, 999, 1000, 4999, 20000, 32767, 32768, 50000, 100000, 3000000 };
	uint32 tc[] = { 0, 1, 300, 1000, 5000, 20000, 65535, 5000000 };
	for(uint32 e : el) for(uint32 c : tc) {
		Real p = RealFromRatio(e, c);
		double f = D(p);
		if(c == 0) f = 32000;   // float: x/0 = inf (or nan for 0/0); fixed caps at 32000
		std::printf("curveprog e%u c%u %.6f\n", e, c, Cap(f));
	}
	// bridge lift (uint16 ms since operational)
	for(uint32 te = 0; te < 65536; te += 997) {
		uint16 timeElapsed = te;
		Real liftHeight;
		if(timeElapsed < 10000) {
#ifdef GTA_NGAGE
			liftHeight = 25.0f - RealFromRatio(timeElapsed, 10000) * 25;
#else
			liftHeight = 25.0f - timeElapsed / 10000.0f * 25.0f;
#endif
		} else if(timeElapsed < 50000) liftHeight = 0.0f;
		else if(timeElapsed < 60000) {
#ifdef GTA_NGAGE
			liftHeight = RealFromRatio(timeElapsed - 50000, 10000) * 25;
#else
			liftHeight = (timeElapsed - 50000) / 10000.0f * 25.0f;
#endif
		} else liftHeight = 25.0f;
		std::printf("bridge t%u %.5f\n", te, D(liftHeight));
	}
	// crusher reward: value 1,000..120,000 x health 0..1000
	int vals[] = { 1000, 9000, 20000, 35000, 60000, 120000 };
	for(int v : vals) for(int h = 0; h <= 1000; h += 125) {
		Real health = R(h * 0.999);
#ifdef GTA_NGAGE
		int32 reward = Min(125, 25 + RealMulToInt(health, v) / 500000);
#else
		int32 reward = Min(125.0f, 25 + v * health * (1.0f / 500000));
#endif
		std::printf("crusher v%d h%d %d\n", v, h, reward);
	}
	// chase record pack/unpack (Record.cpp)
	for(int n = 0; n < 500; n++) {
		double a = Uni(-3.14, 3.14), b = Uni(-0.5, 0.5);
		Real rx = R(cos(a) * cos(b)), sp = R(Uni(-1.9, 1.9)), steer = R(Uni(-0.6, 0.6)), gas = R(Uni(-1, 1));
		int8 prx = (int8)(INT8_MAX * rx);
		int16 psp = (int16)(0.5f * INT16_MAX * sp);
		int8 pst = (int8)(20 * steer), pgas = (int8)(100 * gas);
		std::printf("recpackrx n%d %d\n", n, prx);
		std::printf("recpacksp n%d %d\n", n, psp);
		std::printf("recpackst n%d %d\n", n, pst);
#ifdef GTA_NGAGE
		Real urx = Real(prx) / INT8_MAX, usp = Real(psp) / INT16_MAX * 2, ust = Real(pst) / 20, ugas = Real(pgas) / 100;
#else
		float urx = prx / (float)INT8_MAX, usp = psp / (float)INT16_MAX / 0.5f, ust = pst / 20.0f, ugas = pgas / 100.0f;
#endif
		std::printf("recunpack n%d rx %.6f\n", n, D(urx));
		std::printf("recunpack n%d sp %.6f\n", n, D(usp));
		std::printf("recunpack n%d st %.6f\n", n, D(ust));
		std::printf("recunpack n%d gas %.6f\n", n, D(ugas));
	}
	// random offsets: road blocks, phones, path positions
	for(int r = 0; r < 256; r++) {
#ifdef GTA_NGAGE
		Real rb = Real(r - 128) * 0.003f, pp = Real(r - 128) * 0.01f, pf = RealFromRatio(r, 256);
#else
		float rb = (r - 128.0f) * 0.003f, pp = (r - 128) * 0.01f, pf = r / 256.0f;
#endif
		std::printf("rndrb r%d %.6f\n", r, D(rb));
		std::printf("rndpp r%d %.6f\n", r, D(pp));
		std::printf("rndpf r%d %.6f\n", r, D(pf));
	}
	for(int r = 0; r < 1024; r += 7) {
#ifdef GTA_NGAGE
		Real z = RealFromRatio(r, 16000) + 1.0f;
#else
		float z = r / 16000.0f + 1.0f;
#endif
		std::printf("phone r%d %.7f\n", r, D(z));
	}
	// plane / train path time and position (Plane.cpp, Train.cpp): length x (ms & mask) / window
	{
		double lens[] = { 900, 4000, 9000, 15000, 24000, 32000 };
		uint32 times[] = { 0, 1, 17, 1000, 65535, 131071, 200000, 262143, 400000, 524287, 1000000, 4000000000u };
		for(double L : lens) for(uint32 tm : times) {
			Real len = R(L), dur = R(L / 50.0);
#ifdef GTA_NGAGE
			Real p2 = RealMulFrac(len, tm & 0x7FFFF, 0x80000);
			Real p3 = RealMulFrac(len, tm & 0x1FFFF, 0x20000);
			Real tt = RealMulFrac(dur, tm & 0x1FFFF, 0x20000);
			Real ps = dur / 524.288f;
#else
			float t2 = dur/0x80000; float p2 = 50.0f * (tm & 0x7FFFF) * t2;
			float sp3 = 50.0f*dur/0x20000; float p3 = sp3 * (tm & 0x1FFFF);
			float tt = dur * (float)(tm & 0x1FFFF)/0x20000;
			float ps = dur*1000.0f/0x80000;
#endif
			std::printf("pathpos L%d t%u p2 %.4f\n", (int)L, tm, D(p2));
			std::printf("pathpos L%d t%u p3 %.4f\n", (int)L, tm, D(p3));
			std::printf("pathtime L%d t%u %.5f\n", (int)L, tm, D(tt));
			std::printf("pathspeed L%d %.7f\n", (int)L, D(ps));
		}
	}
	return 0;
}
