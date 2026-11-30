#pragma once

class CVehicle;

enum eDoorState
{
	DOORST_SWINGING,
	// actually wrong though,
	// OPEN is really MAX_ANGLE and CLOSED is MIN_ANGLE
	DOORST_OPEN,
	DOORST_CLOSED
};

class CDoor
{
public:
	Real m_fMaxAngle;
	Real m_fMinAngle;
	// direction of rotation for air resistance
	int8 m_nDirn;
	// axis in which this door rotates
	int8 m_nAxis;
	int8 m_nDoorState;
	Real m_fAngle;
	Real m_fPrevAngle;
	Real m_fAngVel;
	CVector m_vecSpeed;

	CDoor(void);
	void Init(Real minAngle, Real maxAngle, int8 dir, int8 axis) {
		m_fMinAngle = minAngle;
		m_fMaxAngle = maxAngle;
		m_nDirn = dir;
		m_nAxis = axis;
	}
	void Open(Real ratio);
	void Process(CVehicle *veh);
	Real RetAngleWhenClosed(void);	// dead
	Real RetAngleWhenOpen(void);
	Real GetAngleOpenRatio(void);
	bool IsFullyOpen(void);
	bool IsClosed(void);	// dead
};

class CTrainDoor
{
public:
	Real m_fClosedPosn;
	Real m_fOpenPosn;
	int8 m_nDirn;
	int8 m_nDoorState;	// same enum as above?
	int8 m_nAxis;
	Real m_fPosn;
	Real m_fPrevPosn;
	int field_14;	// unused?

	CTrainDoor(void);
	void Init(Real open, Real closed, int8 dir, int8 axis) {
		m_fOpenPosn = open;
		m_fClosedPosn = closed;
		m_nDirn = dir;
		m_nAxis = axis;
	}
	bool IsClosed(void);
	bool IsFullyOpen(void);
	Real RetTranslationWhenClosed(void);
	Real RetTranslationWhenOpen(void);
	void Open(Real ratio);
};
