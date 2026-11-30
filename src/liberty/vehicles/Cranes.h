#pragma once
#include "common.h"

#include "World.h"

class CVehicle;
class CEntity;
class CObject;
class CBuilding;

class CCrane
{
public:
	enum CraneState {
		IDLE = 0,
		GOING_TOWARDS_TARGET = 1,
		LIFTING_TARGET = 2,
		GOING_TOWARDS_TARGET_ONLY_HEIGHT = 3,
		ROTATING_TARGET = 4,
		DROPPING_TARGET = 5
	};
	enum CraneStatus {
		NONE = 0,
		ACTIVATED = 1,
		DEACTIVATED = 2
	};
	CBuilding *m_pCraneEntity;
	CObject *m_pHook;
	int32 m_nAudioEntity;
	Real m_fPickupX1;
	Real m_fPickupX2;
	Real m_fPickupY1;
	Real m_fPickupY2;
	CVector m_vecDropoffTarget;
	Real m_fDropoffHeading;
	Real m_fPickupAngle;
	Real m_fDropoffAngle;
	Real m_fPickupDistance;
	Real m_fDropoffDistance;
	Real m_fPickupHeight;
	Real m_fDropoffHeight;
	Real m_fHookAngle;
	Real m_fHookOffset;
	Real m_fHookHeight;
	CVector m_vecHookInitPos;
	CVector m_vecHookCurPos;
	CVector2D m_vecHookVelocity;
	CVehicle *m_pVehiclePickedUp;
	uint32 m_nTimeForNextCheck;
	uint8 m_nCraneStatus;
	uint8 m_nCraneState;
	uint8 m_nVehiclesCollected;
	bool m_bIsCrusher;
	bool m_bIsMilitaryCrane;
	bool m_bWasMilitaryCrane;
	bool m_bIsTop;

	void Init(void) { memset((void*)this, 0, sizeof(*this)); }
	void Update(void);
	bool RotateCarriedCarProperly(void);
	void FindCarInSectorList(CPtrList* pList);
	bool DoesCranePickUpThisCarType(uint32 mi);
	bool GoTowardsTarget(Real fAngleToTarget, Real fDistanceToTarget, Real fTargetHeight, Real fSpeedMultiplier = 1.0f);
	bool GoTowardsHeightTarget(Real fTargetHeight, Real fSpeedMultiplier = 1.0f);
	void FindParametersForTarget(Real X, Real Y, Real Z, Real* pAngle, Real* pDistance, Real* pHeight);
	void CalcHookCoordinates(Real* pX, Real* pY, Real* pZ);
	void SetHookMatrix(void);

	Real GetHeightToPickup() { return 4.0f + m_fPickupHeight + (m_bIsCrusher ? Real(4.5f) : Real(0.0f)); };
	Real GetHeightToDropoff() { return m_bIsCrusher ? (2.0f + m_fDropoffHeight + 3.0f) : (2.0f + m_fDropoffHeight); }
	Real GetHeightToPickupHeight() { return m_fPickupHeight + (m_bIsCrusher ? Real(7.0f) : Real(4.0f)); }
	Real GetHeightToDropoffHeight() { return m_fDropoffHeight + (m_bIsCrusher ? Real(7.0f) : Real(2.0f)); }
};

VALIDATE_SIZE(CCrane, 128);

class CCranes
{
public:
	static void InitCranes(void);
	static void AddThisOneCrane(CEntity* pCraneEntity);
	static void ActivateCrane(Real fInfX, Real fSupX, Real fInfY, Real fSupY, Real fDropOffX, Real fDropOffY, Real fDropOffZ, Real fHeading, bool bIsCrusher, bool bIsMilitary, Real fPosX, Real fPosY);
	static void DeActivateCrane(Real fX, Real fY);
	static bool IsThisCarPickedUp(Real fX, Real fY, CVehicle* pVehicle);
	static void UpdateCranes(void);
	static bool DoesMilitaryCraneHaveThisOneAlready(uint32 mi);
	static void RegisterCarForMilitaryCrane(uint32 mi);
	static bool HaveAllCarsBeenCollectedByMilitaryCrane(void);
	static bool IsThisCarBeingCarriedByAnyCrane(CVehicle* pVehicle);
	static bool IsThisCarBeingTargettedByAnyCrane(CVehicle* pVehicle);
	static void Save(uint8* buf, uint32* size);
	static void Load(uint8* buf, uint32 size); // out of class in III PC and later because of SecuROM

	static uint32 CarsCollectedMilitaryCrane;
	static int32 NumCranes;
	static CCrane aCranes[NUM_CRANES];
};
