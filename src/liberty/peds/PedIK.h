#pragma once
#include "common.h"
#include "AnimBlendClumpData.h"

struct LimbOrientation
{
	Real yaw;
	Real pitch;
};

struct LimbMovementInfo {
	Real maxYaw;
	Real minYaw;
	Real yawD;
	Real maxPitch;
	Real minPitch;
	Real pitchD;
};

enum LimbMoveStatus {
	ANGLES_SET_TO_MAX, // because given angles were unreachable
	ONE_ANGLE_COULDNT_BE_SET_EXACTLY, // because it can't be reached in a jiffy
	ANGLES_SET_EXACTLY
};

class CPed;

class CPedIK
{
public:
	enum {
		GUN_POINTED_SUCCESSFULLY = 1,
		LOOKAROUND_HEAD_ONLY = 2,
		AIMS_WITH_ARM = 4,
	};

	CPed *Const m_ped;
	LimbOrientation m_headOrient;
	LimbOrientation m_torsoOrient;
	LimbOrientation m_upperArmOrient;
	LimbOrientation m_lowerArmOrient;
	int32 m_flags;

	static LimbMovementInfo ms_torsoInfo;
	static LimbMovementInfo ms_headInfo;
	static LimbMovementInfo ms_headRestoreInfo;
	static LimbMovementInfo ms_upperArmInfo;
	static LimbMovementInfo ms_lowerArmInfo;

	CPedIK(CPed *ped);
	bool PointGunInDirection(Real targetYaw, Real targetPitch);
	bool PointGunInDirectionUsingArm(Real targetYaw, Real targetPitch);
	bool PointGunAtPosition(CVector const& position);
	void GetComponentPosition(RwV3d &pos, uint32 node);
	static RwMatrix *GetWorldMatrix(RwFrame *source, RwMatrix *destination);
	void RotateTorso(AnimBlendFrameData* animBlend, LimbOrientation* limb, bool changeRoll);
	void ExtractYawAndPitchLocal(RwMatrix *mat, Real *yaw, Real *pitch);
	void ExtractYawAndPitchLocalSkinned(AnimBlendFrameData *node, Real *yaw, Real *pitch);
	void ExtractYawAndPitchWorld(RwMatrix *mat, Real *yaw, Real *pitch);
	LimbMoveStatus MoveLimb(LimbOrientation &limb, Real targetYaw, Real targetPitch, LimbMovementInfo &moveInfo);
	bool RestoreGunPosn(void);
	void RotateHead(void);
	bool LookInDirection(Real targetYaw, Real targetPitch);
	bool LookAtPosition(CVector const& pos);
	bool RestoreLookAt(void);
};

VALIDATE_SIZE(CPedIK, 0x28);
