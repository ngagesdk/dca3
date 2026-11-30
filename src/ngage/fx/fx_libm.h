// fx_libm.h - Real/Wide overloads of the libm names used by librw and the
// engine, so `sqrtf(x)`, `sinf(a)` etc. compile unchanged when x is fx::Real.
// Overload resolution picks these exactly; a call with a real float still
// goes to libm, which the float audit (tools/ngage/float_audit.py) reports.
#pragma once
#include "fx_real.h"

#define FX_LIBM1(name, impl) \
	FX_INLINE fx::Real name(fx::Real a) { return impl; } \
	FX_INLINE fx::Real name##f(fx::Real a) { return impl; }
#define FX_LIBM2(name, impl) \
	FX_INLINE fx::Real name(fx::Real a, fx::Real b) { return impl; } \
	FX_INLINE fx::Real name##f(fx::Real a, fx::Real b) { return impl; }

FX_LIBM1(sqrt,  fx::Sqrt(a))
FX_LIBM1(sin,   fx::Sin(a))
FX_LIBM1(cos,   fx::Cos(a))
FX_LIBM1(tan,   fx::Tan(a))
FX_LIBM1(asin,  fx::Asin(a))
FX_LIBM1(acos,  fx::Acos(a))
FX_LIBM1(atan,  fx::Atan(a))
FX_LIBM1(fabs,  fx::Abs(a))
FX_LIBM1(floor, fx::Floor(a))
FX_LIBM1(ceil,  fx::Ceil(a))
FX_LIBM1(exp,   fx::Exp(a))
FX_LIBM1(log,   fx::Log(a))
FX_LIBM1(log10, fx::Log2(a) * fx::Real(0.30102999566398120))
FX_LIBM2(atan2, fx::Atan2(a, b))
FX_LIBM2(pow,   fx::Pow(a, b))
FX_LIBM2(fmin,  fx::Min(a, b))
FX_LIBM2(fmax,  fx::Max(a, b))

FX_INLINE fx::Real sqrt(fx::Wide a)  { return fx::Sqrt(a); }
FX_INLINE fx::Real sqrtf(fx::Wide a) { return fx::Sqrt(a); }

#undef FX_LIBM1
#undef FX_LIBM2
