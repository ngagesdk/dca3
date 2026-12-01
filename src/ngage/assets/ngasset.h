// ngasset.h - N-Gage native asset formats (written by tools/ngage/bake, read by
// the RW_NGAGE librw backend). Integer data only: no IEEE floats reach the device.
//
// Files keep their RenderWare chunk containers (TXD, DFF, IMG/DIR), so the
// engine's loaders work unchanged; only the native payloads are N-Gage-specific.
#pragma once
#include <stdint.h>

#define NG_PLATFORM 14          // rw::PLATFORM_NGAGE (13 is PLATFORM_DC)

// ---- Textures ------------------------------------------------------------
// TEXTURENATIVE chunk -> STRUCT payload:
//   uint32 platform (NG_PLATFORM)
//   uint32 filterAddressing (as RW)
//   char   name[32], mask[32]
//   NgTexHeader
//   palette: uint16 colour[numColors]       (NG_TEX_PAL4 / NG_TEX_PAL8)
//   texels:  PAL4: 2 per byte, low nibble first; PAL8: 1 byte each;
//            RAW16: uint16 each. Row-major, width = 1 << log2w.
// Colours are 12-bit 0x0RGB, the CNRenderer EColor4K texel format.
enum NgTexFormat { NG_TEX_PAL4 = 0, NG_TEX_PAL8 = 1, NG_TEX_RAW16 = 2 };
enum NgTexFlags {
	NG_TEXF_COLORKEY    = 0x01,  // texels equal to NG_COLORKEY are transparent (ETextureColorKey)
	NG_TEXF_TRANSLUCENT = 0x02,  // source had partial alpha: draw with a fixed blend
};
// Transparent texel value. Opaque source colours that would quantise to it are
// moved to NG_COLORKEY_SUBST. (To be confirmed on the device: which texel value
// ETextureColorKey treats as transparent.)
#define NG_COLORKEY        0x0000
#define NG_COLORKEY_SUBST  0x0001

struct NgTexHeader {
	uint8_t  log2w, log2h;
	uint8_t  format;     // NgTexFormat
	uint8_t  flags;      // NgTexFlags
	uint16_t numColors;  // palette entries (0 for RAW16)
	uint16_t reserved;
};
