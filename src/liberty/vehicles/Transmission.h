#pragma once

// On the N-Gage fEngineAcceleration is stored x64: as units/frame^2 it is
// only 50-270 steps of Q16.16 (0.2-1% quantisation, and the top speed
// derived from it moves by more). Divide by ENGINE_ACCEL_SCALE wherever it
// is used as an acceleration.
#ifdef GTA_NGAGE
#define ENGINE_ACCEL_SCALE 64
#else
#define ENGINE_ACCEL_SCALE 1
#endif

struct tGear
{
	Real fMaxVelocity;
	Real fShiftUpVelocity;
	Real fShiftDownVelocity;
};

class cTransmission
{
public:
	// Gear 0 is reverse, 1-5 are forward
	tGear Gears[6];
	char nDriveType;
	char nEngineType;
	int8 nNumberOfGears;
	uint8 Flags;
	Real fEngineAcceleration;
	Real fMaxVelocity;
	Real fMaxCruiseVelocity;
	Real fMaxReverseVelocity;
	Real fCurVelocity;

	void InitGearRatios(void);
	void CalculateGearForSimpleCar(Real speed, uint8 &gear);
	Real CalculateDriveAcceleration(const Real &gasPedal, uint8 &gear, Real &time, const Real &velocity, bool cheat);
};
