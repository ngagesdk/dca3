#pragma once

#include <ctype.h>
#include <type_traits>

class CGeneral
{
public:
	static Real GetATanOfXY(Real x, Real y){
		if(x == 0.0f && y == 0.0f)
			return 0.0f;
		Real xabs = Abs(x);
		Real yabs = Abs(y);

		if(xabs < yabs){
			if(y > 0.0f){
				if(x > 0.0f)
					return 0.5f*PI - Atan2(x / y, 1.0f);
				else
					return 0.5f*PI + Atan2(-x / y, 1.0f);
			}else{
				if(x > 0.0f)
					return 1.5f*PI + Atan2(x / -y, 1.0f);
				else
					return 1.5f*PI - Atan2(-x / -y, 1.0f);
			}
		}else{
			if(y > 0.0f){
				if(x > 0.0f)
					return Atan2(y / x, 1.0f);
				else
					return PI - Atan2(y / -x, 1.0f);
			}else{
				if(x > 0.0f)
					return 2.0f*PI - Atan2(-y / x, 1.0f);
				else
					return PI + Atan2(-y / -x, 1.0f);
			}
		}
	}

	static Real LimitAngle(Real angle)
	{
		Real result = angle;

		while (result >= 180.0f) {
			result -= 2 * 180.0f;
		}

		while (result < -180.0f) {
			result += 2 * 180.0f;
		}

		return result;
	}


	static Real LimitRadianAngle(Real angle)
	{
		Real result = Clamp(angle, -25.0f, 25.0f);

		while (result >= PI) {
			result -= 2 * PI;
		}

		while (result < -PI) {
			result += 2 * PI;
		}
	
		return result;
	}

	// Returns an angle such that x2/y2 looks at x1/y1 with its forward vector if rotated by that angle
	static Real GetRadianAngleBetweenPoints(Real x1, Real y1, Real x2, Real y2)
	{
		Real x = x2 - x1;
		Real y = y2 - y1;

		if (y == 0.0f)
			y = 0.0001f;

		if (x > 0.0f) {
			if (y > 0.0f)
				return PI - Atan2(x / y, 1.0f);
			else
				return -Atan2(x / y, 1.0f);
		} else {
			if (y > 0.0f)
				return -(PI + Atan2(x / y, 1.0f));
			else
				return -Atan2(x / y, 1.0f);
		}
	}
	
	static Real GetAngleBetweenPoints(Real x1, Real y1, Real x2, Real y2)
	{
		return RADTODEG(GetRadianAngleBetweenPoints(x1, y1, x2, y2));
	}

	// should return direction in 0-8 range. fits perfectly to peds' path directions.
	static int GetNodeHeadingFromVector(Real x, Real y)
	{
		Real angle = CGeneral::GetRadianAngleBetweenPoints(x, y, 0.0f, 0.0f);
		if (angle < 0.0f)
			angle += TWOPI;

		angle = DEGTORAD(22.5f) + TWOPI - angle;

		if (angle >= TWOPI)
			angle -= TWOPI;

		return (int)Floor(angle / DEGTORAD(45.0f));
	}

	// Unlike usual string comparison functions, these don't care about greater or lesser
	static bool faststrcmp(const char *str1, const char *str2)
	{
		for (; *str1; str1++, str2++) {
			if (*str1 != *str2)
				return true;
		}
		return *str2 != '\0';
	}

	static bool faststrncmp(const char *str1, const char *str2, uint32 count)
	{
		for(uint32 i = 0; *str1 && i < count; str1++, str2++, i++) {
			if (*str1 != *str2)
				return true;
		}
		return false;
	}

	static bool faststricmp(const char *str1, const char *str2)
	{
		for (; *str1; str1++, str2++) {
#ifndef ASCII_STRCMP
			if (toupper(*str1) != toupper(*str2))
#else
			if (__ascii_toupper(*str1) != __ascii_toupper(*str2))
#endif
				return true;
		}
		return *str2 != '\0';
	}

	// not too sure about all these...
	static uint16 GetRandomNumber(void)
		{ return myrand() & MYRAND_MAX; }
	static bool GetRandomTrueFalse(void)
		{ return GetRandomNumber() < MYRAND_MAX / 2; }
	// Probably don't want to ever reach high
#ifdef GTA_NGAGE
	// GetRandomNumber() is in [0, MYRAND_MAX]; MYRAND_MAX+1 is a power of two,
	// so the fraction is exact in Q16.16 (Real(MYRAND_MAX + 1) would overflow).
	static constexpr int RAND_SHIFT = MYRAND_MAX == 65535 ? 16 : 15;
	static Real GetRandomFraction(void)
		{ return Real::FromRaw((fx::int32)GetRandomNumber() << (16 - RAND_SHIFT)); }
	static Real GetRandomNumberInRange(Real low, Real high)
		{ return low + (high - low)*GetRandomFraction(); }
	// Integer ranges only: a Real literal must not convert to int here (it
	// would make GetRandomNumberInRange(0.1f, 0.25f) return 0), so it takes the
	// Real overload above. Truncates toward zero like (int32)(low + d*frac).
	template<typename A, typename B> requires (std::is_integral_v<A> || std::is_enum_v<A>) && (std::is_integral_v<B> || std::is_enum_v<B>)
	static int32 GetRandomNumberInRange(A low, B high)
		{ return (int32)(((int64)low * (MYRAND_MAX + 1) + ((int64)high - low) * GetRandomNumber()) / (MYRAND_MAX + 1)); }
#else
	static Real GetRandomNumberInRange(Real low, Real high)
		{ return low + (high - low)*(GetRandomNumber()/Real(MYRAND_MAX + 1)); }

#if !defined(INT32_IS_INT) && !defined(GTA_NGAGE)
	static int32 GetRandomNumberInRange(int32 low, int32 high)
		{ return (int32)(low + (high - low)*(GetRandomNumber()/Real(MYRAND_MAX + 1))); }
#endif

	static int32 GetRandomNumberInRange(int low, int high)
		{ return (int32)(low + (high - low)*(GetRandomNumber()/Real(MYRAND_MAX + 1))); }
#endif
	
#if !defined(INT32_IS_INT) && !defined(GTA_NGAGE)
	static int32 GetRandomNumberInRange(int low, const int32& high)
		{ return (int32)(low + (high - low)*(GetRandomNumber()/Real(MYRAND_MAX + 1))); }
#endif
};
