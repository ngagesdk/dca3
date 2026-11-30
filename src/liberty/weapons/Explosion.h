#pragma once

class CEntity;
class CVector;

enum eExplosionType
{
	EXPLOSION_GRENADE,
	EXPLOSION_MOLOTOV,
	EXPLOSION_ROCKET,
	EXPLOSION_CAR,
	EXPLOSION_CAR_QUICK,
	EXPLOSION_HELI,
	EXPLOSION_MINE,
	EXPLOSION_BARREL,
	EXPLOSION_TANK_GRENADE,
	EXPLOSION_HELI_BOMB
};

class CExplosion
{
	eExplosionType m_ExplosionType;
	CVector m_vecPosition;
	Real m_fRadius;
	Real m_fPropagationRate;
	CEntity *m_pCreatorEntity;
	CEntity *m_pVictimEntity;
	MsTimeF m_fStopTime;
	uint8 m_nIteration;
	uint8 m_nActiveCounter;
	MsTimeF m_fStartTime;
	uint32 m_nParticlesExpireTime;
	Real m_fPower;
	bool m_bIsBoat;
	Real m_fZshift;
public:
	static void Initialise();
	static void Shutdown();
	static int8 GetExplosionActiveCounter(uint8 id);
	static void ResetExplosionActiveCounter(uint8 id);
	static uint8 GetExplosionType(uint8 id);
	static CVector *GetExplosionPosition(uint8 id);
	static bool AddExplosion(CEntity *explodingEntity, CEntity *culprit, eExplosionType type, const CVector &pos, uint32 lifetime);
	static void Update();
	static bool TestForExplosionInArea(eExplosionType type, Real x1, Real x2, Real y1, Real y2, Real z1, Real z2);
	static void RemoveAllExplosionsInArea(CVector pos, Real radius);
};

extern CExplosion gaExplosion[NUM_EXPLOSIONS];