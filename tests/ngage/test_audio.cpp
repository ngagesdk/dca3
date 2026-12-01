// Audio conversion checks (built twice by run_audio_test.sh). The formulas are
// written as in AudioLogic.cpp / AudioManager.cpp (fixed form under GTA_NGAGE,
// the original float form otherwise); compare_audio.py compares the builds.
//  * frequencies: base x Real factors (22,050-44,100 Hz never pass through a Real)
//  * doppler, reflection delay, pan index, volume falloff
//  * squared listener distances (GetDistanceSquared form, z weighted 0.2) out to
//    2,000 units and their in-range tests against limits up to 250 units
#include "common.h"
#undef printf
#include <cstdio>
#include <cmath>
#ifdef GTA_NGAGE
void fx::OverflowTrap(const char *w) { std::printf("TRAP %s\n", w); }
static double D(Real r) { return r.raw / 65536.0; }
static double DW(Wide w) { return w.raw / 4294967296.0; }
#define R(x) (Real::FromRaw((int32)std::lround((x) * 65536.0)))
#else
static double D(float r) { return r; }
static double DW(float w) { return w; }
#define R(x) ((float)(x))
#endif

int main()
{
	// frequency formulas over their factor ranges
	for(int i = 0; i <= 40; i++) {
		Real m = R(i / 40.0);            // 0..1 (pedal, skid, modificator)
		Real t = R(i / 20.0);            // 0..2 (time scale, multipliers)
		uint32 base[] = { 11025, 22050, 32000, 44100 };
#ifdef GTA_NGAGE
		std::printf("freq skid i%d %d\n", i, RealMulToInt(m, 13000) + 35000);
		std::printf("freq engine i%d %d\n", i, RealMulToInt(m, 18000) + 14000);
		std::printf("freq jumbo i%d %d\n", i, RealMulToInt(m, 14600) + 29500);
		for(int b = 0; b < 4; b++) std::printf("freq fl i%d b%d %d\n", i, b, RealMulToInt(t, base[b]));
		for(int b = 0; b < 4; b++) std::printf("freq scale i%d b%d %d\n", i, b, RealMulToInt(t, base[b]));
		std::printf("freq dist i%d %d\n", i, RealMulToInt(R(i * 5.0), 10950) / 180 + 22050);
#else
		std::printf("freq skid i%d %d\n", i, (int)(13000 * m + 35000));
		std::printf("freq engine i%d %d\n", i, (int)(18000 * m + 14000));
		std::printf("freq jumbo i%d %d\n", i, (int)(14600 * m + 29500));
		for(int b = 0; b < 4; b++) std::printf("freq fl i%d b%d %u\n", i, b, (uint32)(base[b] * t));
		for(int b = 0; b < 4; b++) std::printf("freq scale i%d b%d %u\n", i, b, (uint32)(base[b] * t));
		std::printf("freq dist i%d %u\n", i, (uint32)((1.0f / 180 * 10950 * (i * 5.0f)) + 22050));
#endif
	}
	// doppler: speed of sound 6.86 (per frame), source speed -1.5..1.5
	for(int i = -30; i <= 30; i++) {
		Real sos = R(6.86), src = R(i / 20.0);
		uint32 oldFreq = 22050;
#ifdef GTA_NGAGE
		uint32 nf = RealMulToInt(sos / (src + sos), oldFreq);
#else
		uint32 nf = (oldFreq * sos) / (src + sos);
#endif
		std::printf("doppler i%d %u\n", i, nf);
	}
	// reflection delay (distance < 100), pan index, volume falloff
	for(int i = 0; i < 100; i++) {
		Real d = R(i * 0.997 + 0.3);
#ifdef GTA_NGAGE
		int32 delay = RealMulToInt(d, 500) / 1029;
#else
		int32 delay = (int32)(d * 500.0f / 1029.0f);
#endif
		std::printf("refl i%d %d\n", i, delay);
		Real maxD = R(60.0), minD = maxD / 5.0f;
		uint8 vol = 127;
		if(minD <= d && d < maxD) vol = (int32)(sq((maxD - minD - (d - minD)) / (maxD - minD)) * 127);
		std::printf("vol i%d %d\n", i, d < maxD ? vol : 0);
		Real x = R((i - 50) * 0.9), dist = R(50.0);
		int32 index = (int32)(x / (dist / 64.0f));
		std::printf("pan i%d %d\n", i, index);
	}
	// squared listener distance (z weighted 0.2) and in-range tests
	double lim[] = { 10, 50, 120, 181, 182, 250 };
	for(int i = 0; i < 400; i++) {
		double a = i * 0.1571, r = i * 5.0 + 0.5;
		CVector v(R(r * cos(a)), R(r * sin(a)), R((i % 7) * 13.0 - 40)), c(R(3.0), R(-2.0), R(1.0));
#ifdef GTA_NGAGE
		Wide d2 = SqrWide(v.x - c.x) + SqrWide(v.y - c.y) + SqrWide((v.z - c.z) * 0.2f);
#else
		float d2 = sq(v.x - c.x) + sq(v.y - c.y) + sq((v.z - c.z) * 0.2f);
#endif
		std::printf("dist2 i%d %.2f\n", i, DW(d2));
		for(int l = 0; l < 6; l++) std::printf("inrange i%d l%d %d\n", i, l, d2 < SqrWide(R(lim[l])) ? 1 : 0);
	}
	return 0;
}
