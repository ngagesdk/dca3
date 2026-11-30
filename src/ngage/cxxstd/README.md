# cxxstd - minimal C++ standard headers for the N-Gage build

The N-Gage toolchain compiles C++ with `-nostdinc++`: there is no C++ standard
library. These headers provide exactly what the converted engine uses, written
for this port, and are only on the include path of N-Gage targets
(`gta3_engine`). Dreamcast/PC builds use the real standard library.

* `<cmath>` deliberately does **not** pull in the C maths library: a leftover
  `sinf`/`sqrt`/... call fails to compile instead of silently becoming
  soft-float code. Real overloads of those names are in `src/ngage/fx/fx_libm.h`.
* Add to these only what the engine needs, and keep it header-only.
