# N-Gage asset pipeline and storage budget

Source: the PC release in `gamefiles/liberty` (934 MB). Target: everything on a
512 MB MMC card, ideally 256 MB. Assets are baked on the PC by
`tools/ngage/bake/` into N-Gage native formats (`src/ngage/assets/ngasset.h`):
integer data only, RenderWare chunk containers kept so the engine's loaders
(TXD store, streaming, IMG/DIR) work unchanged. The RW_NGAGE librw backend
only *reads* these formats; no IEEE floats reach the device.

## Budget (measured 2026-12-01; "est." = not baked yet)

| asset | PC | N-Gage | method |
|---|---:|---:|---|
| world/vehicle/ped textures (`gta3.img` TXDs, 7,823) | 98.4 MB | **8.6 MB** (baked) | 32 px cap (64 for vehicles/peds/weapons), 12-bit colour, PAL4/PAL8 |
| models (`gta3.img` DFFs, 3,138) | 72.5 MB | ~20–25 MB est. | int16 positions, int16 UV, 8-bit light, no normals for prelit geometry |
| collision (`models/Coll`) | 3.6 MB | ~3 MB est. | dca3's compressed format |
| animations (`ped.ifp`, `cuts.img`) | 45.6 MB | ~15–20 MB est. | int16 keyframes |
| radio, police, chat (4.4 h) | 522 MB | **127 MB** @16 kHz / 87 MB @11 kHz | mono 4-bit IMA ADPCM (stereo 32 kHz ADPCM in the PC data) |
| sound effects (`sfx.RAW`, 3,032 samples, mostly 12 kHz) | 81 MB | ~20 MB | 16-bit PCM -> 4-bit IMA ADPCM, rates kept |
| mission dialogue + cutscene audio (55 min WAV/MP3) | 58 MB | ~26 MB | 16 kHz mono ADPCM (no MP3 decoding on a 104 MHz ARM) |
| HUD, fonts, frontend, loading screens (other TXDs) | ~45 MB | ~3 MB est. | as textures; console-button TXDs dropped |
| data, text | ~11 MB | ~11 MB | as is |
| movies | 38 MB | 0 | dropped |
| **total** | **934 MB** | **~255 MB** (16 kHz radio) / **~215 MB** (11 kHz) | |

So 512 MB fits with room to spare; 256 MB fits with the radio at 11 kHz.

## Textures (done: `bake_textures.py`)

* Size cap 32 px for world textures and 64 for vehicle/ped/weapon TXDs (from
  `default.ide`); non-power-of-two sizes are resampled. Downscaling is a box
  filter on premultiplied alpha (transparent texels don't bleed).
* Colour: 12-bit `0x0RGB` (CNRenderer's EColor4K). Stored as PAL4 (≤16
  colours: 3,325 textures), PAL8 (≤256, median-cut above that: 4,498), never
  RAW16. On the device the indices expand to 16-bit texels unless CLUT
  textures work (see below).
* Alpha: binary alpha (fences, foliage) -> colour key below 50%. Partial alpha
  (glass, smoke; 769 textures) -> only near-zero alpha is keyed, the rest keeps
  its colour and the texture is flagged `NG_TEXF_TRANSLUCENT` for a fixed 50%
  blend (CNRenderer only has constant blend factors, no per-texel alpha).
* One stray PS2-format TXD in the PC data (`ISLANDLODCOMINDNT.TXD`) gets grey
  8×8 placeholders with the original names.
* RAM: 2 bytes per texel; the 1.3 MB texture budget holds ~650 k texels
  (~630 textures at 32×32). All baked textures together are 9.4 M texels.
* `ngview.py` decodes the baked format (reference for the device reader) and
  draws original-vs-baked contact sheets.

## Open questions for the device (bench `gta3nrbench`, "texture features")

* Which texel value `ETextureColorKey` treats as transparent: the format uses
  `NG_COLORKEY` = 0x0000 and moves opaque black to 0x0001; if the device keys a
  different value, only the constant changes.
* Whether `SetTextureCLUT` makes 8-bit index textures work (no render state
  enables it, and the draw functions take 16-bit texels): if it does, textures
  stay at 1 byte per texel in RAM (half).
* Constant 50% blending, and blending together with the colour key (the
  translucent-texture path).

## Next

1. Models: N-Gage native geometry for `gta3_render` (baker reads PC DFFs with
   librw on the host; device reads native data chunks).
2. IMG writer: rebuild `gta3.img`/`gta3.dir` from baked entries.
3. Audio baker (ffmpeg -> IMA ADPCM) once the sound backend exists.
4. Animations, collision, HUD/front-end TXDs.
