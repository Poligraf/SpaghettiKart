#!/bin/sh
# Builds the game for the Pandory DX (or, with "host", the same code for this PC, for tests).
#   sh build.sh [device|device-test|host|host-asan|host-tsan|pgo]     paths come from the environment: PDX, WORK, KIT (GCC 13.3 ARM compiler), CXXRT; pgo: called by pgo.sh
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SRC=$(cd "$HERE/../.." && pwd)
PDX=${PDX:-/opt/pandorydx}; WORK=${WORK:-$PDX/ports/spaghettikart}; KIT=${KIT:-$PDX/ports/.cache/cps2-kit/pandory-cps2-builder/sdk/gcc13}
CXXRT=${CXXRT:-$PDX/ports/amiberry/build/cxxrt/inst}
# The engine is used at the commit the game pins, plus our patch.
if ! grep -q gPandorySkipPicture "$SRC/libultraship/src/fast/Fast3dWindow.cpp"; then
  git -C "$SRC/libultraship" apply "$HERE/libultraship-pandory.patch"
fi
export CMAKE_POLICY_VERSION_MINIMUM=3.5
L="-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache -DCMAKE_BUILD_TYPE=Release -DPANDORY=ON"
# The libraries CMake would download, from an earlier build here if there is one (pinned versions, nothing to update).
for l in imgui threadpool prism monocypher tomlplusplus dr_libs; do
  [ "${1:-device}" != host ] && [ -d "$WORK/build/host/_deps/$l-src" ] && EXTRA="$EXTRA -DFETCHCONTENT_SOURCE_DIR_$(echo $l | tr a-z A-Z)=$WORK/build/host/_deps/$l-src"
done
if [ "${1:-device}" = host ]; then
  B=$WORK/build/host; D=$WORK/build/deps-host
  cmake -S "$SRC" -B "$B" -G Ninja $L -DCMAKE_PREFIX_PATH="$D" -DPANDORY_TEST=ON $EXTRA
elif [ "$1" = host-asan ] || [ "$1" = host-tsan ]; then # the PC build with checks for memory errors, or for data races between threads
  B=$WORK/build/$1; D=$WORK/build/deps-host; F="-fsanitize=address,undefined -fsanitize-recover=address -fno-sanitize=alignment,vptr"; [ "$1" = host-tsan ] && F="-fsanitize=thread"
  cmake -S "$SRC" -B "$B" -G Ninja $L -DCMAKE_PREFIX_PATH="$D" -DPANDORY_TEST=ON -DCMAKE_C_FLAGS_RELEASE="-O1 -g $F" -DCMAKE_CXX_FLAGS_RELEASE="-O1 -g $F" -DCMAKE_EXE_LINKER_FLAGS="$F" $EXTRA
else
  export PATH="$KIT/usr/bin:$PATH" LD_LIBRARY_PATH="$KIT/host-lib"
  B=$WORK/build/pandory; [ "$1" = device-test ] && { B=$WORK/build/pandory-test; EXTRA="$EXTRA -DPANDORY_TEST=ON"; }; [ "$1" = pgo ] && B=$WORK/build/pandory-pgo; D=$WORK/build/deps
  cmake -S "$SRC" -B "$B" -G Ninja $L -DCMAKE_TOOLCHAIN_FILE="$HERE/gcc13_armhf.cmake" -DPANDORY_SDK="$PDX" -DPANDORY_CXXRT="$CXXRT" \
    -DPANDORY_DEPS="$D" -DPANDORY_SDL2_INCLUDE="${SDL2INC:-$PDX/ports/.cache/inc207}" -DCMAKE_PREFIX_PATH="$D" -DCMAKE_FIND_ROOT_PATH="$D" $EXTRA
fi
cmake --build "$B" --target Spaghettify -j${JOBS:-7}
