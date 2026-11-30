#pragma once

enum eAspectRatio 
{
	// Make sure these work the same as FrontEndMenuManager.m_PrefsUseWideScreen
	// without widescreen support
	AR_AUTO,
	AR_4_3,
	AR_5_4,
	AR_16_10,
	AR_16_9,
	AR_21_9,
	
	AR_MAX,
};

class CDraw
{
private:
	static Real ms_fNearClipZ;
	static Real ms_fFarClipZ;
	static Real ms_fFOV;
#ifdef ASPECT_RATIO_SCALE
	// we use this variable to scale a lot of 2D elements
	// so better cache it
	static Real ms_fAspectRatio;
	// similar thing for 3D rendering
	static Real ms_fScaledFOV;
#endif
public:
	static Real ms_fLODDistance;	// set but unused?

	static uint8 FadeValue;
	static uint8 FadeRed;
	static uint8 FadeGreen;
	static uint8 FadeBlue;
	
#ifdef PROPER_SCALING	
	static bool ms_bProperScaling;
#endif
#ifdef FIX_RADAR
	static bool ms_bFixRadar;	
#endif
#ifdef FIX_SPRITES
	static bool ms_bFixSprites;	
#endif

	static void SetNearClipZ(Real nearclip) { ms_fNearClipZ = nearclip; }
	static Real GetNearClipZ(void) { return ms_fNearClipZ; }
	static void SetFarClipZ(Real farclip) { ms_fFarClipZ = farclip; }
	static Real GetFarClipZ(void) { return ms_fFarClipZ; }

	static void SetFOV(Real fov);
	static Real GetFOV(void) { return ms_fFOV; }
#ifdef ASPECT_RATIO_SCALE
	static Real GetScaledFOV(void) { return ms_fScaledFOV; }
#else
	static Real GetScaledFOV(void) { return ms_fFOV; }
#endif

	static Real FindAspectRatio(void);
#ifdef ASPECT_RATIO_SCALE
	static Real ConvertFOV(Real fov);
	static Real GetAspectRatio(void) { return ms_fAspectRatio; }
	static void SetAspectRatio(Real ratio) { ms_fAspectRatio = ratio; }
#else
	static Real GetAspectRatio(void) { return FindAspectRatio(); }
#endif
	
#ifdef PROPER_SCALING	
	static Real ScaleY(Real y);
#endif 
};
