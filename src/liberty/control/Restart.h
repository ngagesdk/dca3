#pragma once

#define NUM_RESTART_POINTS 8

class CRestart
{
public:
	static void AddPoliceRestartPoint(const CVector&, Real);
	static void AddHospitalRestartPoint(const CVector&, Real);
	static void OverrideNextRestart(const CVector&, Real);

	static void FindClosestHospitalRestartPoint(const CVector &, CVector *, Real *);
	static void FindClosestPoliceRestartPoint(const CVector &, CVector *, Real *);
	static void Initialise();
	static void CancelOverrideRestart();

	static void LoadAllRestartPoints(uint8 *buf, uint32 size);
	static void SaveAllRestartPoints(uint8 *buf, uint32 *size);

	static uint8 OverrideHospitalLevel;
	static uint8 OverridePoliceStationLevel;
	static bool bFadeInAfterNextArrest;
	static bool bFadeInAfterNextDeath;

	static bool bOverrideRestart;
	static CVector OverridePosition;
	static Real OverrideHeading;

	static CVector HospitalRestartPoints[NUM_RESTART_POINTS];
	static Real HospitalRestartHeadings[NUM_RESTART_POINTS];
	static uint16 NumberOfHospitalRestarts;

	static CVector PoliceRestartPoints[NUM_RESTART_POINTS];
	static Real PoliceRestartHeadings[NUM_RESTART_POINTS];
	static uint16 NumberOfPoliceRestarts;
};
