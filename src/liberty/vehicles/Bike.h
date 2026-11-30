#pragma once

#include "Vehicle.h"

// some miami bike leftovers

enum eBikeNodes {
	BIKE_NODE_NONE,
	BIKE_CHASSIS,
	BIKE_FORKS_FRONT,
	BIKE_FORKS_REAR,
	BIKE_WHEEL_FRONT,
	BIKE_WHEEL_REAR,
	BIKE_MUDGUARD,
	BIKE_HANDLEBARS,
	BIKE_NUM_NODES
};

class CBike : public CVehicle
{
public:
	RwFrame *m_aBikeNodes[BIKE_NUM_NODES]; // assuming
	uint8 unk1[96];
	AnimationId m_bikeSitAnimation;
	uint8 unk2[180];
	Real m_aSuspensionSpringRatio[4];

	/* copied from VC, one of the floats here is gone, assuming m_bike_unused1 */
	Real m_aSuspensionSpringRatioPrev[4];
	Real m_aWheelTimer[4];
	//Real m_bike_unused1;
	int m_aWheelSkidmarkType[2];
	bool m_aWheelSkidmarkBloody[2];
	bool m_aWheelSkidmarkUnk[2];
	Real m_aWheelRotation[2];
	Real m_aWheelSpeed[2];
	Real m_aWheelPosition[2];
	Real m_aWheelBasePosition[2];
	Real m_aSuspensionSpringLength[4];
	Real m_aSuspensionLineLength[4];
	Real m_fHeightAboveRoad;
	/**/

	Real m_fTraction;
};