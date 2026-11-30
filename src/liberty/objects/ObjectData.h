#pragma once

class CObject;

class CObjectInfo
{
public:
	Real m_fMass;
	Real m_fTurnMass;
	Real m_fAirResistance;
	Real m_fElasticity;
	Real m_fBuoyancy;
	Real m_fUprootLimit;
	Real m_fCollisionDamageMultiplier;
	uint8 m_nCollisionDamageEffect;
	uint8 m_nSpecialCollisionResponseCases;
	bool m_bCameraToAvoidThisObject;
};
VALIDATE_SIZE(CObjectInfo, 0x20);

class CObjectData
{
	static CObjectInfo ms_aObjectInfo[NUMOBJECTINFO];
public:
	static void Initialise(const char *filename);
	static void SetObjectData(int32 modelId, CObject &object);
};
