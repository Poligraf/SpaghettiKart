#!/bin/sh
# Builds the test shims: build/shim-host.so (PC: keys, screenshots) and build/shim-arm.so (qemu: keys, fake GL).
PDX=${PDX:-/opt/pandorydx}; B=${B:-$PDX/ports/spaghettikart/build}; K=${KIT:-$PDX/ports/.cache/cps2-kit/pandory-cps2-builder/sdk/gcc13}
cd "$(dirname "$0")/.." || exit 1
gcc -O2 -shared -fPIC tests/shim.c -o "$B/shim-host.so" -ldl -lSDL2 -lGLESv2 || exit 1
export PATH="$K/usr/bin:$PATH" LD_LIBRARY_PATH="$K/host-lib"
arm-linux-gnueabihf-readelf -W --dyn-syms "$PDX/libraries_from_pandoradx/libGLESv2.so" | awk '$7!="UND" && $8 ~ /^gl[A-Z]/ {sub(/@.*/,"",$8); print $8}' | sort -u |
  grep -vE "^gl(GetString|BufferData|TexImage2D|GetShaderiv|GetProgramiv|GetIntegerv|CheckFramebufferStatus|CreateShader|CreateProgram|GenTextures|GenBuffers|GenFramebuffers|GenRenderbuffers)$" |
  sed 's/.*/int &(void) { return 0; }/' > "$B/glstubs.c"
sh cc.sh "$PDX" x -O2 -shared -fPIC -w -DNULL_GL -I"$PDX/ports/.cache/inc207" -I"$PDX/ports/.cache/inc207/SDL2" tests/shim.c "$B/glstubs.c" -o "$B/shim-arm.so" -ldl -Wl,--allow-shlib-undefined && echo "shims OK"
