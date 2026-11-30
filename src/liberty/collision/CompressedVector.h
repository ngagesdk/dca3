#pragma once
#include <cmath>
struct CompressedVector
{
#ifdef COMPRESSED_COL_VECTORS
	int16 x, y, z;
#ifdef GTA_NGAGE
	// 1/128 units: Q16.16 raw = value << 9, exact and division-free
	CVector Get(void) const { return CVector(Real::FromRaw(x << 9), Real::FromRaw(y << 9), Real::FromRaw(z << 9)); };
#else
	CVector Get(void) const { return CVector(x, y, z)/128.0f; };
#endif
	void SetFixed(int16 x, int16 y, int16 z) { this->x = x; this->y = y; this->z = z; };
#ifdef GTA_PS2
	void Unpack(uint128 &qword) const {
		__asm__ volatile (
			"lh      $8, 0(%1)\n"
			"lh      $9, 2(%1)\n"
			"lh      $10, 4(%1)\n"
			"pextlw  $10, $8\n"
			"pextlw  $2, $9, $10\n"
			"sq      $2, %0\n"
			: "=m" (qword)
			: "r" (this)
			: "$8", "$9", "$10", "$2"
		);
	}
#else
	void Unpack(int32 *qword) const {
		qword[0] = x;
		qword[1] = y;
		qword[2] = z;
		qword[3] = 0;	// junk
	}
#endif
#else
	Real x, y, z;
	CVector Get(void) const { return CVector(x, y, z); };
	void Set(Real x, Real y, Real z) { this->x = x; this->y = y; this->z = z; };
#endif
};