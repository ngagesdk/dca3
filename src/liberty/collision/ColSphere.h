#pragma once

#include "SurfaceTable.h"

struct alignas(8) CColSphere
{
	// NB: this has to be compatible with a CVuVector
	CVector center;
	Real radius;
	uint8 surface;
	uint8 piece;
	void Set(Real radius, uint8 surf = SURFACE_DEFAULT, uint8 piece = 0) {
		this->radius = radius;
		this->surface = surf;
		this->piece = piece;
	}
	void Set(Real radius, const CVector &center, uint8 surf = SURFACE_DEFAULT, uint8 piece = 0);
};