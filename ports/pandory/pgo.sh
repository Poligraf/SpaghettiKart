#!/bin/sh
# Profile-guided build (GCC 13): an instrumented build plays real races under qemu, then the game is compiled for what it did.
#   sh pgo.sh gen      instrumented test build
#   sh pgo.sh train    plays the races of tests/pgo_train.py (needs mk64.o2r in $DATA)
#   (needs tests/shim.sh run once for the fake GL)
#   sh pgo.sh use      optimized: $WORK/build/pandory-pgo/Spaghettify (for the device) and Spaghettify-test (with the test hooks)
# The objects must stay in the same folder for gen and use: GCC finds a file's counts by the object's path.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SRC=$(cd "$HERE/../.." && pwd)
PDX=${PDX:-/opt/pandorydx}; WORK=${WORK:-$PDX/ports/spaghettikart}; KIT=${KIT:-$PDX/ports/.cache/cps2-kit/pandory-cps2-builder/sdk/gcc13}
DATA=${DATA:-$WORK/build/data}; B=$WORK/build/pandory-pgo; T=$WORK/build/pgo-train; SHIM=$WORK/build/pgo_shim.o
export PDX WORK KIT
case "$1" in
gen)
  rm -rf "$B"
  PATH="$KIT/usr/bin:$PATH" LD_LIBRARY_PATH="$KIT/host-lib" arm-linux-gnueabihf-gcc -O2 -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -c "$HERE/tests/pgo_shim.c" -o "$SHIM"
  EXTRA="-DPANDORY_PGO=gen -DPANDORY_PGO_SHIM=$SHIM -DPANDORY_TEST=ON" sh "$HERE/build.sh" pgo ;;
train)
  python3 -I "$HERE/tests/pgo_train.py" "$B/Spaghettify" "$WORK/build/shim-arm.so" "$DATA" "$T" ;;
use)
  [ -d "$T/gcda" ] || { echo "no training data: sh pgo.sh train"; exit 1; }
  G="$T/gcda$(realpath -m "$B")"; [ -d "$G" ] || { echo "no counts in $G"; exit 1; }
  rm -rf "$B"; mkdir -p "$B"; cp -r "$G/." "$B/"; echo "profile files: $(find "$B" -name '*.gcda' | wc -l)"
  EXTRA="-DPANDORY_PGO=use -DPANDORY_TEST=ON" sh "$HERE/build.sh" pgo; cp "$B/Spaghettify" "$B/Spaghettify-test"
  EXTRA="-DPANDORY_PGO=use -DPANDORY_TEST=OFF" sh "$HERE/build.sh" pgo ;;
*) echo "usage: pgo.sh gen | train | use"; exit 1 ;;
esac
