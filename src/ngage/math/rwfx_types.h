// rwfx_types.h - fixed-point layouts of the RenderWare vector/matrix types.
// The N-Gage build of librw must use exactly these definitions so that
// CVector/CMatrix can alias RW memory as the original engine does.
#pragma once
#include "fx_real.h"

using fx::Real;
using fx::Wide;

#ifdef LIBRW
// Engine build: librw (with float32 = fx::Real under GTA_NGAGE) provides
// RwV2d/RwV3d/RwMatrix (same layout as below) and the RwMatrix functions.
#include <rwcore.h>
#define NGAGE_HAVE_LIBRW_FX
#else
struct RwV2d { Real x, y; };
struct RwV3d { Real x, y, z; };

enum { rwMATRIXTYPEORTHONORMAL = 1, rwMATRIXINTERNALIDENTITY = 0x20000 };

// RW naming: right/up/at/pos. GTA's "forward" is RW "up", GTA "up" is RW "at".
struct RwMatrix {
	RwV3d right; fx::uint32 flags;
	RwV3d up;    fx::uint32 pad1;
	RwV3d at;    fx::uint32 pad2;
	RwV3d pos;   fx::uint32 pad3;
};

#endif // LIBRW

#ifndef NGAGE_HAVE_LIBRW_FX
// Until librw is ported, matrix "update" only refreshes the flags.
inline RwMatrix *RwMatrixUpdate(RwMatrix *m) { m->flags &= ~rwMATRIXINTERNALIDENTITY; return m; }
inline RwMatrix *RwMatrixCreate() { RwMatrix *m = new RwMatrix; m->flags = 0; return m; }
inline void RwMatrixDestroy(RwMatrix *m) { delete m; }
#endif
