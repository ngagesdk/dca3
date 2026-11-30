// maths.h (N-Gage) - replaces src/liberty/math/maths.h. Same function names,
// Real instead of float. Every call is integer-only (see fx_real.h).
#pragma once
#include "rwfx_types.h"

typedef fx::Real float_t_fx;          // marker type used by the float audit

FX_INLINE Real Sin(Real x)  { return fx::Sin(x); }
FX_INLINE Real Cos(Real x)  { return fx::Cos(x); }
FX_INLINE fx::SinCosPair SinCos(Real x) { return fx::SinCos(x); }
FX_INLINE Real Tan(Real x)  { return fx::Tan(x); }
FX_INLINE Real Abs(Real x)  { return fx::Abs(x); }
// Integer Abs: without these, Abs(int) converted the int to a Real (wrapping above 32,767)
FX_INLINE int Abs(int x)  { return x < 0 ? -x : x; }
FX_INLINE long long Abs(long long x)  { return x < 0 ? -x : x; }
FX_INLINE Real Sqrt(Real x) { return fx::Sqrt(x); }
FX_INLINE Real Sqrt(Wide x) { return fx::Sqrt(x); }
FX_INLINE Real RecipSqrt(Real x) { return fx::RecipSqrt(x); }
FX_INLINE Real RecipSqrt(Wide x) { return fx::RecipSqrt(x); }
FX_INLINE Real RecipSqrt(Real x, Real y) { return x * fx::RecipSqrt(y); }
FX_INLINE Real Asin(Real x) { return fx::Asin(x); }
FX_INLINE Real Acos(Real x) { return fx::Acos(x); }
FX_INLINE Real Atan(Real x) { return fx::Atan(x); }
FX_INLINE Real Atan2(Real y, Real x) { return fx::Atan2(y, x); }
FX_INLINE Real Pow(Real x, Real y) { return fx::Pow(x, y); }
FX_INLINE Real Floor(Real x) { return fx::Floor(x); }
FX_INLINE Real Ceil(Real x)  { return fx::Ceil(x); }
FX_INLINE Real Invert(Real x) { return fx::Recip(x); }
FX_INLINE Real Div(Real x, Real y) { return x / y; }
FX_INLINE Real Fmac(Real a, Real b, Real c) { return a * b + c; }
FX_INLINE Real Lerp(Real a, Real b, Real t) { return fx::Lerp(a, b, t); }

// Scale-safe helpers shared with the float build (common.h has the float
// versions): squares and ratios of squares stay in 64 bits.
FX_INLINE Wide SqrWide(Real x) { return fx::Sqr(x); }
FX_INLINE Real Ratio(Wide a, Wide b) { return fx::RatioWide(a, b); }

// Replacements for the global float helpers in common.h
FX_INLINE Real Min(Real a, Real b) { return fx::Min(a, b); }
FX_INLINE Real Max(Real a, Real b) { return fx::Max(a, b); }
FX_INLINE Real Clamp(Real v, Real lo, Real hi) { return fx::Clamp(v, lo, hi); }

#define PI    (fx::kPi)
#define TWOPI (fx::kTwoPi)
#define HALFPI (fx::kHalfPi)
#define DEGTORAD(x) ((x) * fx::Real(0.017453292519943295))
#define RADTODEG(x) ((x) * fx::Real(57.29577951308232))
