// Checks for the objects/weapons/explosion/boat/audio conversion (built twice
// by run_objects_test.sh: fixed point and float). One "name value" per line.
#include "common.h"
#undef printf
#include <cstdio>
#ifdef GTA_NGAGE
void fx::OverflowTrap(const char *w) { std::printf("TRAP %s\n", w); }
static double D(Real r) { return r.raw / 65536.0; }
static double D(Wide w) { return (double)w.raw / 4294967296.0; }
#else
static double D(float r) { return r; }
#endif
static Real Mass(int kg) { return Real(kg) / MASS_UNIT_KG; }   // kg -> engine mass unit

int main()
{
	// object.dat masses (kg as text) -> engine units; the "immovable" test
	const char *mtxt[] = { "0.5", "50.0", "120.5", "1500", "2500.5", "30000", "99999" };
	for(int i = 0; i < 7; i++) {
		Real m = ReadMassFromKg(mtxt[i]);
		double kg = D(m) * MASS_UNIT_KG;
		std::printf("objmass %s %.4f\n", mtxt[i], kg > 32000 ? 32000.0 : kg);   // capped on the N-Gage
		std::printf("immovable %s %d\n", mtxt[i], m >= KG(99998.0f) ? 1 : 0);
	}
	// explosion knock-back: speed change = force / mass, force = dir * power*dmg/1400*mass
	int powers[] = { 100, 300, 1000 }, masses[] = { 70, 1400, 5000, 25000 };
	for(int p = 0; p < 3; p++)
		for(int dm = 1; dm <= 4; dm++)
			for(int k = 0; k < 4; k++) {
				Real fPower = Real(powers[p]), fDamageMultiplier = Real(dm) / 4, mass = Mass(masses[k]);
				CVector vecDistance(Real(3), Real(-4), Real(1)); Real fMagnitude = vecDistance.Magnitude();
				CVector f = vecDistance / Max(fMagnitude, 0.01f) * (fPower * fDamageMultiplier / 1400.0f * mass);
				std::printf("explode p%d d%d m%d %.7f\n", p, dm, k, D((f / mass).Magnitude()));
			}
	// boat water resistance (kg-based in the original) and the "magic" factor
	int boatKg[] = { 600, 1800, 5000 };
	for(int b = 0; b < 3; b++)
		for(int v = 1; v <= 30; v += 4) {
			Real m = Mass(boatKg[b]), vol = Real(v) / 2;
			Real resistance = vol * (MassToKg(m) / 1000) * vol;
			std::printf("boatres b%d v%d %.5f\n", b, v, D(resistance));
			for(int s = 0; s <= 4; s += 2) {
				Real fwdSpeed = Real(s) / 10;
				std::printf("boatmagic b%d v%d s%d %.5f\n", b, v, s, D((fwdSpeed * fwdSpeed + 0.05f) * resistance + 1.0f));
			}
		}
	for(int t = 1; t <= 100; t *= 3) {   // turn rate 0.001 .. 0.081 rad/frame
		Real tx = Real(t) / Real(1000);   // Real/Real rounds; Real/int truncates toward zero
		std::printf("boatturn t%d %.6f\n", t, D(1.0f / ((1000.0f * tx) * tx + 1.0f)));
	}
	for(int d = -30000; d <= 30000; d += 7500)   // |v|^2 * delta / 2500, |v| 0.1 .. 1.6
		for(int sp = 1; sp <= 16; sp *= 2) {
			CVector v(Real(sp) / 10, 0, 0);
			std::printf("boatspeedup d%d s%d %.5f\n", d, sp, D(v.MagnitudeSqr() * Real(d) / Real(2500)));
		}
	// collision sound: impulse in engine units -> kg, capped (sound saturates)
	int impKg[] = { 0, 1, 16, 160, 1600, 16000, 30000 };
	for(int i = 0; i < 7; i++) {
		Real power = Real(impKg[i]) / MASS_UNIT_KG;
#ifdef GTA_NGAGE
		power = power >= Real(2000) ? Real(32000) : MassToKg(power);
#endif
		std::printf("audiopower %d %.3f\n", impKg[i], D(power));
		std::printf("audioquiet %d %d\n", impKg[i], power < 0.01f ? 1 : 0);
	}
	// weapon knock-back on a 70 kg ped and bullet hits on objects
	Real ped = Mass(70);
	Real f[] = { KG(-5.0f), KG(3.0f), KG(5.0f), KG(-6.0f), KG(-2.0f), KG(-4.0f), KG(7.5f) };
	for(int i = 0; i < 7; i++) std::printf("weaponkick f%d %.8f\n", i, D(f[i] / ped));
	// explosion debris angle from one random number
	for(int r = 0; r < 65536; r += 8191) std::printf("angle r%d %.5f\n", r, D(RealFromRatio(r, 256) * 6.28f));
	return 0;
}
