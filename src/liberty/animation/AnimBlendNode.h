#pragma once

#include "AnimBlendSequence.h"

class CAnimBlendAssociation;

// The interpolated state between two key frames in a sequence
class CAnimBlendNode
{
public:
	// for slerp
	Real theta;		// angle between quaternions
	Real invSin;		// 1/Sin(theta)
	// indices into array in sequence
	int32 frameA;		// next key frame
	Real remainingTime;	// time until frames have to advance
	CAnimBlendPlayer* player;
	CAnimBlendSequence *sequence;
	CAnimBlendAssociation *association;

	void Init(void);
	void Destroy(void);
	bool Update(CVector &trans, CQuaternion &rot, Real weight);
	bool NextKeyFrame(void);
	bool FindKeyFrame(Real t);
	void CalcDeltas(void);
	void GetCurrentTranslation(CVector &trans, Real weight);
	void GetEndTranslation(CVector &trans, Real weight);
};


VALIDATE_SIZE(CAnimBlendNode, 0x1C);
