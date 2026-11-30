#pragma once
class CVector;

class CCurves
{
public:
	static Real CalcSpeedScaleFactor(CVector*, CVector*, Real, Real, Real, Real);
	static void CalcCurvePoint(CVector*, CVector*, CVector*, CVector*, Real, int32, CVector*, CVector*);
};
