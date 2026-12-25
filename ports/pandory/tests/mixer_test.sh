#!/bin/sh
# The sound mixer on the PC (SSE2) against the device's NEON code under qemu. Prints SAME for each buffer alignment.
PDX=${PDX:-/opt/pandorydx}; B=${B:-$PDX/ports/spaghettikart/build}; K=${KIT:-$PDX/ports/.cache/cps2-kit/pandory-cps2-builder/sdk/gcc13}
cd "$(dirname "$0")/../../.." || exit 1
I="-I. -Iinclude -Isrc -Ilibultraship/include -Ilibultraship/include/libultraship -I$B/pandory/_deps/sse2neon -DPANDORY=1 -DF3DEX_GBI=1 -D_LANGUAGE_C -DNON_MATCHING=1 -DAVOID_UB=1 -w"
rm -f "$B"/mixer-pc "$B"/mixer-arm; RC=0
for O in 0 2 8; do
  gcc -O3 -ffast-math $I -DOFF=$O ports/pandory/tests/mixer_test.c -o "$B/mixer-pc" -lm || exit 1
  PATH="$K/usr/bin:$PATH" LD_LIBRARY_PATH=$K/host-lib sh ports/pandory/cc.sh "$PDX" x -O3 -ffast-math $I -DOFF=$O ports/pandory/tests/mixer_test.c -o "$B/mixer-arm" -lm || exit 1
  "$B/mixer-pc" > "$B/mixer.a"; qemu-arm-static -L "$PDX/ports/.sysroot" -E LD_LIBRARY_PATH="$PDX/libraries_from_pandoradx" "$B/mixer-arm" > "$B/mixer.b"
  if [ -s "$B/mixer.a" ] && cmp "$B/mixer.a" "$B/mixer.b"; then echo "offset $O: SAME"; else echo "offset $O: FAIL"; diff "$B/mixer.a" "$B/mixer.b"; RC=1; fi
done
exit $RC
