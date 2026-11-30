#!/bin/bash
# Builds tests/ngage/test_peds.cpp twice (fixed point and float) and compares:
# unit conversions of the literal ped/car impulses and the new timer helpers.
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${OUT:-/tmp/gta3_pedtest}
mkdir -p $OUT
cd $ROOT/liberty
INC=$(sed -n '/^INCLUDE = /,/^-Igit-version/p' common.mk | grep -o -- '-I[^ ]*' | tr '\n' ' ')
COMMON="-std=gnu++20 -O1 -w -fpermissive -DLIBRW -I.. -I../vendor/librw/src -no-pie"
FXSRCS="../src/ngage/fx/fx_math.cpp ../src/ngage/fx/fx_scan.cpp ../src/ngage/fx/fx_luts.cpp ../src/ngage/math/Vector.cpp ../src/ngage/math/Matrix.cpp ../src/ngage/math/Quaternion.cpp"
g++ $COMMON -DGTA_NGAGE -DNGAGE -DRW_NGAGE -DNGAGE_FX_CHECK -I../src/ngage/math -I../src/ngage/fx $INC ../tests/ngage/test_peds.cpp $FXSRCS \
    -Wl,--unresolved-symbols=ignore-all -o $OUT/peds_fixed
g++ $COMMON -DRW_DC -DDC_SIM -DMACOS64 -U_WIN32 -I../vendor/koshle -I../vendor/emu $INC ../tests/ngage/test_peds.cpp \
    -Wl,--unresolved-symbols=ignore-all -o $OUT/peds_float
$OUT/peds_fixed > $OUT/fixed.txt
$OUT/peds_float > $OUT/float.txt
python3 $ROOT/tests/ngage/compare_peds.py $OUT/fixed.txt $OUT/float.txt
