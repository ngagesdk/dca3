// fx_math.cpp - integer kernels for fx_real.h. No floating point, no
// hardware divide, no CLZ: everything is table seed + Newton iteration.
#include "fx_real.h"

namespace fx {

// 1/M for M = m/2^32 in [0.5,1). Returns Q2.30 (value in (1,2]).
#ifndef FX_RECIP_NEWTON_STEPS
// Two steps: seed error ~2^-9 -> 2^-18 -> ~2^-29 (Q2.30 limit). One step
// leaves ~1e-5 relative error, i.e. 0.02 units when halving a world
// coordinate of 2000; two keep every quotient within a few raw steps.
#define FX_RECIP_NEWTON_STEPS 2
#endif
static FX_INLINE uint32 RecipCore(uint32 m, int steps = FX_RECIP_NEWTON_STEPS)
{
	uint32 y = lut::kRecip[(m >> 23) & 0xff];
	for(int k = 0; k < steps; k++) {
		uint32 my = (uint32)(((uint64)m * y) >> 32);   // M*y, Q2.30
		uint32 e  = 0x80000000u - my;                  // 2 - M*y
		y = (uint32)(((uint64)y * e) >> 30);
	}
	return y;
}

int32 DivRaw(int32 a, int32 b)
{
	if(b == 0) return a >= 0 ? 0x7fffffff : -0x7fffffff;
	bool neg = (a ^ b) < 0;
	uint32 ua = a < 0 ? (uint32)-a : (uint32)a;
	uint32 ub = b < 0 ? (uint32)-b : (uint32)b;
	int n = Clz32(ub);
	uint32 y = RecipCore(ub << n);
	// a*2^16/b = ua * y * 2^(n-46)
	int s = 46 - n;
	uint64 q = ((uint64)ua * y + ((uint64)1 << (s - 1))) >> s;
	int32 r = q > 0x7fffffffu ? 0x7fffffff : (int32)q;
	return neg ? -r : r;
}

int32 RecipRaw(int32 a)
{
	return DivRaw(0x10000, a);
}

// 1/a with one Newton step (~1e-5 relative): about 45 cycles cheaper on the
// device. For results that are used once and are not accumulated, e.g. the
// 1/z of a projected vertex.
int32 RecipRawFast(int32 b)
{
	if(b == 0) return 0x7fffffff;
	bool neg = b < 0;
	uint32 ub = neg ? (uint32)-b : (uint32)b;
	int n = Clz32(ub);
	if(n >= 30) return RecipRaw(b);                     // |b| < 4 steps: result near the limit
	uint32 y = RecipCore(ub << n, 1);
	int s = 30 - n;                                     // 2^32/b = y * 2^(n-30)
	uint64 q = ((uint64)y + ((uint64)1 << (s - 1))) >> s;
	int32 r = q > 0x7fffffffu ? 0x7fffffff : (int32)q;
	return neg ? -r : r;
}

// 1/sqrt(M) for M = m/2^32 in [0.25,1). Returns Q2.30.
static FX_INLINE uint32 RsqrtCore(uint32 m)
{
	uint32 y = lut::kRsqrt[(m >> 24) - 64];
	for(int k = 0; k < 2; k++) {
		uint32 t1 = (uint32)(((uint64)m * y) >> 32);   // M*y   Q2.30
		uint32 t  = (uint32)(((uint64)t1 * y) >> 30);  // M*y*y Q2.30
		uint32 e  = 0xC0000000u - t;                   // 3 - M*y*y
		y = (uint32)(((uint64)y * e) >> 31);           // y*(3-My^2)/2
	}
	return y;
}

// Shared normalisation: x = M * 2^(64-2h), M in [0.25,1)
static FX_INLINE uint32 Normalise64(uint64 x, int &h)
{
	int k = Clz64(x) & ~1;
	h = k >> 1;
	return (uint32)((x << k) >> 32);
}

int32 SqrtRaw64(uint64 x)
{
	if(x == 0) return 0;
	int h;
	uint32 m = Normalise64(x, h);
	uint32 s = (uint32)(((uint64)m * RsqrtCore(m)) >> 32); // sqrt(M), Q2.30
	// raw = 2^8 * sqrt(x) = s * 2^(10-h)
	int sh = 10 - h;
	if(sh >= 0) {
		uint64 r = (uint64)s << sh;
		return r > 0x7fffffffu ? 0x7fffffff : (int32)r;
	}
	sh = -sh;
	return (int32)((s + (1u << (sh - 1))) >> sh);
}

// 32-bit-only path: x = M * 2^(32-k), k even, M in [0.25,1).
// raw = 2^8 * sqrt(x) = s >> (6 + k/2), all shifts 32-bit.
int32 SqrtRaw(uint32 x)
{
	if(x == 0) return 0;
	int k = Clz32(x) & ~1;
	uint32 m = x << k;
	uint32 s = (uint32)(((uint64)m * RsqrtCore(m)) >> 32);  // sqrt(M), Q2.30
	int sh = 6 + (k >> 1);
	return (int32)((s + (1u << (sh - 1))) >> sh);
}

uint32 IsqrtU64(uint64 v)
{
	if(v == 0) return 0;
	int h;
	uint32 m = Normalise64(v, h);
	uint32 s = (uint32)(((uint64)m * RsqrtCore(m)) >> 32);  // sqrt(M), Q2.30
	// sqrt(v) = s * 2^(2-h)
	uint32 r;
	if(h <= 2) r = s << (2 - h);
	else r = (s + (1u << (h - 3))) >> (h - 2);
	// one integer correction step towards round(sqrt(v))
	uint64 r2 = (uint64)r * r;
	if(r2 > v && r2 - v > r) r--;
	else if(r2 < v && v - r2 > r) r++;
	return r;
}

bool NormaliseRaw(int32 &x, int32 &y, int32 &z)
{
	uint64 s = (uint64)((int64)x * x) + (uint64)((int64)y * y) + (uint64)((int64)z * z);
	if(s == 0) return false;
	int h;
	uint32 m = Normalise64(s, h);
	uint32 yv = RsqrtCore(m);
	// unit_raw = c * 65536 / sqrt(s) = c * yv * 2^(h-46)
	int sh = 46 - h;
	int64 half = (int64)1 << (sh - 1);
	x = (int32)(((int64)x * yv + half) >> sh);
	y = (int32)(((int64)y * yv + half) >> sh);
	z = (int32)(((int64)z * yv + half) >> sh);
	return true;
}

Real DivWide(Wide a, Real b)
{
	return RatioWide(a, Wide(b));
}

int32 RsqrtRaw64(uint64 x)
{
	int h;
	uint32 m = Normalise64(x, h);
	uint32 y = RsqrtCore(m);
	// x is Q32.32: raw = 2^16/sqrt(x/2^32) = 2^32/sqrt(x) = y * 2^(h-30)
	int sh = 30 - h;
	if(sh <= 0) return 0x7fffffff;
	if(sh >= 63) return 0;
	return (int32)(((uint64)y + ((uint64)1 << (sh - 1))) >> sh);
}

// raw = 2^24 / sqrt(x) = y >> (22 - k/2)
int32 RsqrtRaw(uint32 x)
{
	int k = Clz32(x) & ~1;
	uint32 m = x << k;
	uint32 y = RsqrtCore(m);
	int sh = 22 - (k >> 1);
	return (int32)((y + (1u << (sh - 1))) >> sh);
}

int32 Atan2Raw(int32 y, int32 x)
{
	if(x == 0 && y == 0) return 0;
	uint32 ax = x < 0 ? (uint32)-x : (uint32)x;
	uint32 ay = y < 0 ? (uint32)-y : (uint32)y;
	bool swap = ay > ax;
	uint32 num = swap ? ax : ay, den = swap ? ay : ax;
	// t = num/den in [0,1], Q16 (0..65536)
	int n = Clz32(den);
	uint32 rc = RecipCore(den << n);
	int s = 46 - n;
	uint32 t = (uint32)(((uint64)num * rc + ((uint64)1 << (s - 1))) >> s);
	if(t > 0x10000) t = 0x10000;
	uint32 i = t >> 8;
	int32 f = (int32)(t & 0xff);
	int32 a0 = lut::kAtan[i];
	int32 a = i < 256 ? a0 + (((lut::kAtan[i + 1] - a0) * f) >> 8) : a0;
	if(swap) a = 102944 - a;          // pi/2 - a
	if(x < 0) a = 205887 - a;         // pi - a
	return y < 0 ? -a : a;
}

int32 Exp2Raw(int32 a)
{
	int i = a >> 16;                  // floor
	uint32 f = (uint32)a & 0xffff;
	if(i >= 15) return 0x7fffffff;
	if(i < -17) return 0;
	uint32 idx = f >> 8, fr = f & 0xff;
	uint32 v0 = lut::kExp2[idx];
	uint32 v = v0 + (uint32)(((uint64)(lut::kExp2[idx + 1] - v0) * fr) >> 8); // Q2.30
	int sh = 14 - i;                  // Q2.30 -> Q16.16 then * 2^i
	if(sh <= 0) return (int32)(v << -sh);
	return (int32)((v + (1u << (sh - 1))) >> sh);
}

int32 Log2Raw(int32 a)
{
	if(a <= 0) return -0x7fffffff;
	uint32 u = (uint32)a;
	int n = Clz32(u);
	uint32 m = u << n;                // [2^31,2^32): 1.f
	uint32 idx = (m >> 23) & 0xff;
	int32 fr = (int32)((m >> 15) & 0xff);
	int32 l0 = lut::kLog2[idx];
	int32 l = l0 + (((lut::kLog2[idx + 1] - l0) * fr) >> 8);
	return ((15 - n) << 16) + l;
}

int Format(char *buf, int size, Real v, int decimals)
{
	char tmp[24];
	int len = 0;
	int32 r = v.raw;
	bool neg = r < 0;
	uint32 u = neg ? (uint32)-r : (uint32)r;
	uint32 ip = u >> 16, fp = u & 0xffff;
	if(neg) tmp[len++] = '-';
	char digits[12]; int nd = 0;
	do { digits[nd++] = (char)('0' + ip % 10); ip /= 10; } while(ip);
	while(nd) tmp[len++] = digits[--nd];
	if(decimals > 0) {
		tmp[len++] = '.';
		for(int d = 0; d < decimals && d < 6; d++) {
			fp *= 10;
			tmp[len++] = (char)('0' + (fp >> 16));
			fp &= 0xffff;
		}
	}
	int n = len < size - 1 ? len : size - 1;
	for(int k = 0; k < n; k++) buf[k] = tmp[k];
	if(size > 0) buf[n] = 0;
	return n;
}

Real RatioWide(Wide a, Wide b)
{
	if(b.raw == 0) return Real::FromRaw(a.raw >= 0 ? 0x7fffffff : -0x7fffffff);
	bool neg = (a.raw < 0) != (b.raw < 0);
	uint64 ua = a.raw < 0 ? (uint64)-a.raw : (uint64)a.raw;
	uint64 ub = b.raw < 0 ? (uint64)-b.raw : (uint64)b.raw;
	if(ua == 0) return Real::FromRaw(0);
	int n = Clz64(ub);
	uint32 y = RecipCore((uint32)((ub << n) >> 32));        // ~2^62 / top32(ub)
	int k = 64 - Clz64(ua) - 32;                            // keep 32 bits of a
	if(k < 0) k = 0;
	uint64 a32 = ua >> k;
	// a*2^16/b = a32 * y * 2^(n + k - 78)
	int s = 78 - n - k;
	int32 r;
	if(s <= 0) r = 0x7fffffff;
	else if(s >= 64) r = 0;
	else {
		uint64 q = ((a32 * y) >> (s - 1)) + 1;               // a32, y < 2^32: no overflow
		q >>= 1;                                             // rounded
		r = q > 0x7fffffffu ? 0x7fffffff : (int32)q;
	}
	return Real::FromRaw(neg ? -r : r);
}

Divisor MakeDivisor(int32 b)
{
	Divisor d;
	d.zero = b == 0;
	d.neg = b < 0;
	uint32 ub = b < 0 ? (uint32)-b : (uint32)b;
	if(d.zero) { d.y = 0; d.s = 16; return d; }
	int n = Clz32(ub);
	d.y = RecipCore(ub << n);
	d.s = 46 - n;            // as in DivRaw: a*2^16/b = a*y >> (46-n)
	return d;
}

int32 PowRaw(int32 x, int32 y)
{
	if(x <= 0) return 0;
	int32 e = x - 0x10000;                              // x - 1, Q16
	if(e >= -0x2000 && e <= 0x2000) {
		// ln(1+e) = e - e^2/2 + e^3/3 - ..., Q32 (|e| <= 1/8: 8 terms ~1e-8)
		int64 e32 = (int64)e << 16, p = e32, ln = 0;
		for(int k = 1; k <= 8; k++) {
			ln += (k & 1) ? p / k : -(p / k);          // constant divisors: shifts/multiplies
			p = (p * e32) >> 32;
		}
		// t = y * ln(x), Q32. y is Q16.16.
		int64 t = (ln * y) >> 16;
		if(t >= -((int64)1 << 31) && t <= ((int64)1 << 31)) {   // |t| <= 0.5
			// e^t = 1 + t + t^2/2! + ... (7 terms ~3e-8)
			int64 sum = (int64)1 << 32, term = (int64)1 << 32;
			for(int k = 1; k <= 7; k++) {
				term = ((term * t) >> 32) / k;
				sum += term;
			}
			int64 r = (sum + 0x8000) >> 16;
			return r > 0x7fffffff ? 0x7fffffff : (int32)r;
		}
	}
	return Exp2Raw((int32)(((int64)y * Log2Raw(x)) >> 16));
}

static FX_INLINE uint32 Div10(uint32 x) { return (uint32)(((uint64)x * 0xCCCCCCCDu) >> 35); }   // exact for all uint32

Real ParseReal(const char *s, const char **end)
{
	const char *p = s;
	while(*p == ' ' || *p == '\t') p++;
	bool neg = false;
	if(*p == '-' || *p == '+') neg = *p++ == '-';
	uint64 ip = 0;
	int nd = 0;
	while(*p >= '0' && *p <= '9') { if(ip < 100000) ip = ip * 10 + (uint32)(*p - '0'); p++; nd++; }
	uint32 digits[9]; int nf = 0;
	if(*p == '.') {
		p++;
		while(*p >= '0' && *p <= '9') { if(nf < 9) digits[nf++] = (uint32)(*p - '0'); p++; nd++; }
	}
	if(nd == 0) { if(end) *end = s; return Real::FromRaw(0); }
	// fraction in Q28 by Horner from the last digit: f = (f + d) / 10
	uint32 f = 0;
	for(int k = nf - 1; k >= 0; k--) f = Div10(f + (digits[k] << 28));
	uint64 v = (ip << 16) + ((f + (1u << 11)) >> 12);          // Q16.16, rounded
	if(*p == 'e' || *p == 'E') {
		const char *q = p + 1;
		bool eneg = false;
		if(*q == '-' || *q == '+') eneg = *q++ == '-';
		if(*q >= '0' && *q <= '9') {
			int e = 0;
			while(*q >= '0' && *q <= '9') { if(e < 100) e = e * 10 + (*q - '0'); q++; }
			p = q;
			for(int k = 0; k < e && v; k++) {
				if(eneg) v = v > 0xffffffffu - 5 ? Div10(0xfffffffau) : Div10((uint32)v + 5);
				else { v *= 10; if(v > 0x7fffffffu) { v = 0x7fffffffu; break; } }
			}
		}
	}
	if(v > 0x7fffffffu) v = 0x7fffffffu;
	if(end) *end = p;
	return Real::FromRaw(neg ? -(int32)v : (int32)v);
}

Real FromFloatBits(uint32 bits)
{
	bool neg = bits >> 31;
	int e = (int)((bits >> 23) & 0xff);
	uint32 m = bits & 0x7fffff;
	if(e == 0xff) return Real::FromRaw(m ? 0 : (neg ? -0x7fffffff : 0x7fffffff));
	if(e == 0) return Real::FromRaw(0);              // zero/denormal: far below Q16.16
	m |= 0x800000;
	// value = m * 2^(e-150); raw = m * 2^(e-134)
	int sh = e - 134;
	int64 r;
	if(sh >= 0) r = sh > 8 ? 0x7fffffffLL : (int64)m << sh;
	else if(sh <= -25) r = 0;
	else r = ((int64)m + ((int64)1 << (-sh - 1))) >> -sh;
	if(r > 0x7fffffff) r = 0x7fffffff;
	return Real::FromRaw(neg ? -(int32)r : (int32)r);
}

} // namespace fx
