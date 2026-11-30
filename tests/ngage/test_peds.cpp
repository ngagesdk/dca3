// Ped conversion checks (built twice by run_peds_test.sh: fixed point and float).
// Prints one "name value" line per case; compare_peds.py compares the builds.
//  * literal impulses on peds/cars: speed change = KG(force) / mass in both
//    unit systems (16 kg units on the N-Gage, kg on Dreamcast)
//  * the car-shake frequency and the 1400 kg mass ratio from PedFight
//  * RealMulToInt (ms timers) and RealFromRatio (timer / 600, wrapped timers)
#include "common.h"
#undef printf
#include <cstdio>
#ifdef GTA_NGAGE
void fx::OverflowTrap(const char *w) { std::printf("TRAP %s\n", w); }
static double D(Real r) { return r.raw / 65536.0; }
#else
static double D(float r) { return r; }
#endif

static Real Mass(int kg)
{
#ifdef GTA_NGAGE
	return Real(kg) / MASS_UNIT_KG;
#else
	return Real(kg);
#endif
}

int main()
{
	// Each converted literal impulse, applied to the bodies it acts on in the game.
	// peds (Ped.cpp, PedFight.cpp, PlayerPed.cpp): 70 kg ped
	{
		Real m = Mass(70);
		Real f[] = { KG(1.0f), KG(2.0f), KG(-4.0f), KG(8.5f), KG(4.5f), KG(3.0f), KG(0.05f) };
		for(int i = 0; i < 7; i++) std::printf("dvped f%d %.9f\n", i, D(f[i] / m));
		for(int mm = 1; mm <= 20; mm++) std::printf("punch mm%d %.9f\n", mm, D(MassFromKg(Real(mm) * 0.6f) / m));
	}
	// vehicles: pushes from peds (30, 50) and the car kicks (-100, -60), 0.8 .. 25 t
	int carKg[] = { 800, 1400, 2500, 5000, 25000 };
	for(int c = 0; c < 5; c++) {
		Real m = Mass(carKg[c]);
		Real f[] = { KG(30.0f), KG(50.0f), KG(-100.0f), KG(-60.0f) };
		for(int i = 0; i < 4; i++) std::printf("dvcar c%d f%d %.9f\n", c, i, D(f[i] / m));
		for(int sp = 1; sp <= 8; sp++) {
			Real carSpeed = Real(sp) / 40;   // 0.025 .. 0.2 u/frame
			std::printf("shake c%d s%d %.6f\n", c, sp, D(carSpeed * KG(200000.0f) / m + 80.0f));
		}
		std::printf("massratio c%d %.6f\n", c, D(Min(m / KG(1400.0f), Real(1.0f))));
	}
	// objects: thrown objects / bonnets (KG(1) turn force, KG(10) bonnet), 5 .. 50 kg
	int objKg[] = { 5, 10, 25, 50 };
	for(int o = 0; o < 4; o++) {
		Real m = Mass(objKg[o]);
		std::printf("dvobj o%d f0 %.9f\n", o, D(KG(1.0f) / m));
		std::printf("dvobj o%d f1 %.9f\n", o, D(KG(10.0f) / m));
	}
	// RealMulToInt: 280 * dist * interval (dist 0.5..8, interval 0.5..200) and 1000 * animLength
	for(int d = 1; d <= 16; d *= 2)
		for(int iv = 1; iv <= 400; iv *= 4) {
			Real prod = (Real(d) / 2) * (Real(iv) / 2);
			std::printf("ms280 d%d i%d %d\n", d, iv, RealMulToInt(prod, 280));
		}
	for(int l = 1; l <= 60; l += 7)
		std::printf("ms1000 l%d %d\n", l, RealMulToInt(Real(l) / 8, 1000));
	// RealFromRatio: (timer - now) / 600, including timers that have passed (wrap)
	uint32 now = 1000000;
	int32 offs[] = { 0, 1, 599, 600, 601, 6000, 59999, -1, -600, -100000 };
	for(int i = 0; i < 10; i++) {
		uint32 timer = now + offs[i];
		Real t = RealFromRatio(timer - now, 600);
		std::printf("ratio o%d %.6f\n", offs[i], D(t) > 32000 ? 32000.0 : D(t));
		std::printf("ratiobranch o%d %d\n", offs[i], t <= 0.0f ? 1 : 0);
	}
	return 0;
}
