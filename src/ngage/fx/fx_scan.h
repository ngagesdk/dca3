// fx_scan.h - sscanf for data files with fixed-point fields.
#pragma once
#include "fx_real.h"

namespace fx {

// Like sscanf, but "%f" stores into a Real* (via ParseReal, no floating
// point). Supported: whitespace (skips any), literal characters, %s %c %d %i
// %u %x %f %%. Returns the number of fields stored, or -1 if the input ended
// before the first conversion (as sscanf does).
int ScanReals(const char *s, const char *fmt, ...);

}
