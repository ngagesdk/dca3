// Host-only accuracy test for src/ngage/fx. Uses <cmath> as the reference;
// this file never ships to the device.
#include "fx_real.h"
#include <cmath>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using namespace fx;
static int g_traps = 0;
void fx::OverflowTrap(const char *) { g_traps++; }
static double D(Real r) { return r.raw / 65536.0; }
static Real R(double d) { return Real::FromRaw((int32)llround(d * 65536.0)); }
static int fails = 0;
static void check(const char *name, double maxerr, double tol) {
	printf("%-10s max abs err %.3e  (tol %.1e) %s\n", name, maxerr, tol, maxerr <= tol ? "ok" : "FAIL");
	if(maxerr > tol) fails++;
}
int main() {
	double e;
	e = 0; for(double a = -40; a < 40; a += 0.00137) { e = fmax(e, fabs(D(Sin(R(a))) - sin(D(R(a))))); e = fmax(e, fabs(D(Cos(R(a))) - cos(D(R(a))))); }
	check("sin/cos", e, 6e-5);
	e = 0; for(double y = -300; y < 300; y += 1.7) for(double x = -300; x < 300; x += 2.3) e = fmax(e, fabs(D(Atan2(R(y), R(x))) - atan2(D(R(y)), D(R(x)))));
	check("atan2", e, 6e-5);
	e = 0; for(double a = 0.0005; a < 32000; a *= 1.013) e = fmax(e, fabs(D(Sqrt(R(a))) - sqrt(D(R(a)))) / fmax(1.0, sqrt(a)));
	check("sqrt rel", e, 3e-5);
	e = 0; for(double a = 1; a < 1e9; a *= 1.11) { Wide w = Wide::FromRaw((int64)(a * 4294967296.0)); e = fmax(e, fabs(D(Sqrt(w)) - sqrt(a)) / sqrt(a)); }
	check("sqrtWide", e, 3e-5);
	e = 0; for(double a = 0.01; a < 30000; a *= 1.017) { double ref = 1 / sqrt(D(R(a))); e = fmax(e, fabs(D(RecipSqrt(R(a))) - ref) / fmax(1.0, ref)); }
	check("rsqrt", e, 3e-5);
	e = 0; for(double a = -3000; a < 3000; a += 3.31) for(double b = 0.05; b < 500; b *= 1.37) { double ref = D(R(a)) / D(R(b)); if(fabs(ref) < 30000) e = fmax(e, fabs(D(R(a) / R(b)) - ref) / fmax(1.0, fabs(ref))); }
	check("div rel", e, 2e-5);
	e = 0; for(double a = -10; a < 10; a += 0.0123) e = fmax(e, fabs(D(Exp2(R(a))) - exp2(D(R(a)))) / fmax(1.0, exp2(a)));
	check("exp2", e, 3e-5);
	e = 0; for(double a = 0.01; a < 30000; a *= 1.03) e = fmax(e, fabs(D(Log2(R(a))) - log2(D(R(a)))));
	check("log2", e, 6e-5);
	e = 0; for(double t = 0.1; t < 3; t += 0.1) e = fmax(e, fabs(D(Pow(Real(0.98), R(t))) - pow(0.98, D(R(t)))));
	check("pow", e, 1e-4);
	e = 0; for(double a = -1; a <= 1; a += 0.001) { e = fmax(e, fabs(D(Asin(R(a))) - asin(D(R(a))))); e = fmax(e, fabs(D(Acos(R(a))) - acos(D(R(a))))); }
	check("asin/acos", e, 2e-3);  // steep near +-1; table error is below Q16.16 elsewhere
	// decimal text -> Real (data loaders)
	{ const char *cases[] = { "0", "1", "-1", "0.5", "1500.0", "-0.2", "22.0", ".75", "3.14159265", "0.0001", "  12.5x", "1e3", "2.5E-2", "-7.125e+1", "32767.99", "99999", "-" };
	  double want[] = { 0, 1, -1, 0.5, 1500, -0.2, 22, 0.75, 3.14159265, 0.0001, 12.5, 1000, 0.025, -71.25, 32767.99, 32767.99998, 0 };
	  double e2 = 0; for(int i = 0; i < 17; i++) { double got = ParseReal(cases[i]).raw / 65536.0; e2 = fmax(e2, fabs(got - want[i])); }
	  const char *end; ParseReal("  12.5x", &end); if(*end != 'x') e2 = 1; ParseReal("abc", &end); if(*end != 'a') e2 = 1;
	  check("ParseReal", e2, 1.6e-5); }
	// IEEE float bits -> Real (binary game files)
	{ float vals[] = { 0.0f, 1.0f, -1.0f, 0.5f, 1500.25f, -0.2f, 3.14159265f, 1e-6f, 1e-3f, 32767.5f, 1e9f, -1e9f, 127.99f };
	  double e2 = 0; for(float v : vals) { uint32_t b; memcpy(&b, &v, 4); double got = FromFloatBits(b).raw / 65536.0;
	    const double mx = 2147483647.0 / 65536; double want = v > mx ? mx : v < -mx ? -mx : llround((double)v * 65536) / 65536.0; e2 = fmax(e2, fabs(got - want)); }
	  check("FromFloatBits", e2, 1e-9); }
	// Real (op) float literal must not pick the integer shortcut (0.5f -> 0)
	{ Real a = 3; Real b = a * 0.5f, c = a / 2.5f, d = 0.25f * a; a *= 0.5f;
	  bool ok = b.raw == 98304 && c.raw == 78643 && d.raw == 49152 && a.raw == 98304;
	  printf("Real * 0.5f etc. use the literal: %s\n", ok ? "yes" : "NO"); if(!ok) fails++; }
	// literal folding + Wide protects squares (and keeps small ones: Q32.32)
	{ Wide t = Sqr(Real::FromRaw(196)); if(t.raw != 196LL * 196) fails++; printf("(0.003)^2 as Wide raw = %lld (expect 38416)\n", t.raw); }
	Real big = 200; Wide sq = Sqr(big);
	printf("200^2 as Wide = %lld (expect 40000), traps so far %d\n", sq.raw >> 32, g_traps);
	if((sq.raw >> 32) != 40000 || g_traps) fails++;
	Real over = big * big; (void)over;
	printf("200*200 as Real trapped: %s\n", g_traps == 1 ? "yes" : "NO"); if(g_traps != 1) fails++;
	char buf[32]; Format(buf, sizeof buf, Real(-12.345), 3); printf("format: %s\n", buf);
	printf(fails ? "FAILED %d\n" : "ALL PASS\n", fails);
	return fails != 0;
}
