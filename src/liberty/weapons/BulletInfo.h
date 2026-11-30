#pragma once

#include "WeaponType.h"

class CEntity;

class CBulletInfo
{
	eWeaponType m_eWeaponType;
	CEntity* m_pSource;
	MsTimeF m_fTimer; // big mistake (a ms timestamp in a float)
	bool m_bInUse;
	CVector m_vecPosition;
	CVector m_vecSpeed;
	int16 m_nDamage;
public:
	enum {
		NUM_BULLETS = 100
	};
	static void Initialise(void);
	static void Shutdown(void);
	static bool AddBullet(CEntity* pSource, eWeaponType type, CVector vecPosition, CVector vecSpeed);
	static void Update(void);
	static bool TestForSniperBullet(Real x1, Real x2, Real y1, Real y2, Real z1, Real z2);
};