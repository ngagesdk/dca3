#!/bin/bash
# Builds tests/ngage/test_control.cpp twice (fixed point and float) and compares
# the control/script conversions (script VM, curves, AI curve timing, ...).
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${OUT:-/tmp/gta3_ctltest}
mkdir -p $OUT
cd $ROOT/liberty
INC=$(sed -n '/^INCLUDE = /,/^-Igit-version/p' common.mk | grep -o -- '-I[^ ]*' | tr '\n' ' ')
COMMON="-std=gnu++20 -O1 -w -fpermissive -DLIBRW -I.. -I../vendor/librw/src -no-pie"
FXSRCS="../src/ngage/fx/fx_math.cpp ../src/ngage/fx/fx_scan.cpp ../src/ngage/fx/fx_luts.cpp ../src/ngage/math/Vector.cpp ../src/ngage/math/Matrix.cpp ../src/ngage/math/Quaternion.cpp"
g++ $COMMON -DGTA_NGAGE -DNGAGE -DRW_NGAGE -DNGAGE_FX_CHECK -I../src/ngage/math -I../src/ngage/fx $INC ../tests/ngage/test_control.cpp ../src/liberty/control/Curves.cpp $FXSRCS \
    -Wl,--unresolved-symbols=ignore-all -o $OUT/ctl_fixed
g++ $COMMON -DRW_DC -DDC_SIM -DMACOS64 -U_WIN32 -I../vendor/koshle -I../vendor/emu $INC ../tests/ngage/test_control.cpp ../src/liberty/control/Curves.cpp \
    -Wl,--unresolved-symbols=ignore-all -o $OUT/ctl_float
$OUT/ctl_fixed > $OUT/fixed.txt
$OUT/ctl_float > $OUT/float.txt
python3 $ROOT/tests/ngage/compare_control.py $OUT/fixed.txt $OUT/float.txt
