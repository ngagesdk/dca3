// VuVector.h (N-Gage) - the PS2 VU vector reduces to a padded CVector.
#pragma once
#include "Vector.h"
class alignas(8) CVuVector : public CVector
{
public:
	Real w;
	CVuVector(void) {}
	CVuVector(Real x, Real y, Real z) : CVector(x, y, z) {}
	CVuVector(Real x, Real y, Real z, Real w) : CVector(x, y, z), w(w) {}
	CVuVector(const CVector &v) : CVector(v) {}
};
