#pragma once

#include "Vehicle.h"

enum eBoatNodes
{
	BOAT_MOVING = 1,
	BOAT_RUDDER,
	BOAT_WINDSCREEN,
	NUM_BOAT_NODES
};

class CBoat : public CVehicle
{
public:
	// 0x288
	Real m_fThrustZ;
	Real m_fThrustY;
	CVector m_vecMoveRes;
	CVector m_vecTurnRes;
	Real m_fMovingRotation;
	int32 m_boat_unused1;
	RwFrame *m_aBoatNodes[NUM_BOAT_NODES];
	uint8 bBoatInWater : 1;
	uint8 bPropellerInWater : 1;
	bool m_bIsAnchored;
	Real m_fOrientation;
	int32 m_boat_unused2;
	Real m_fDamage;
	CEntity *m_pSetOnFireEntity;
	bool m_boat_unused3;
	Real m_fAccelerate;
	Real m_fBrake;
	Real m_fSteeringLeftRight;
	uint8 m_nPadID;
	int32 m_boat_unused4;
	Real m_fVolumeUnderWater;
	CVector m_vecBuoyancePoint;
	Real m_fPrevVolumeUnderWater;
	int16 m_nDeltaVolumeUnderWater;
	uint16 m_nNumWakePoints;
	CVector2D m_avec2dWakePoints[32];
	Real m_afWakePointLifeTime[32];

	CBoat(int, uint8);

	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector v);
	virtual void PreRender(void) {};
	virtual void Render(void);
	virtual void ProcessControlInputs(uint8);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component) { return true; }
	virtual void BlowUpCar(CEntity *ent);
	
	void RenderWaterOutPolys(void);
	void ApplyWaterResistance(void);
	void SetupModelNodes();
	void PruneWakeTrail(void);
	void AddWakePoint(CVector point);

	static CBoat *apFrameWakeGeneratingBoats[4];
	
	static bool IsSectorAffectedByWake(CVector2D sector, Real fSize, CBoat **apBoats);
	static Real IsVertexAffectedByWake(CVector vecVertex, CBoat *pBoat);
	static void FillBoatList(void);

#ifdef COMPATIBLE_SAVES
	virtual void Save(uint8*& buf);
	virtual void Load(uint8*& buf);
#endif
	static const uint32 nSaveStructSize;

};

VALIDATE_SIZE(CBoat, 0x484);

extern Real MAX_WAKE_LENGTH;
extern Real MIN_WAKE_INTERVAL;
extern Real WAKE_LIFETIME;