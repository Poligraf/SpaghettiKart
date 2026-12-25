#!/bin/sh
# Static libraries the Pandory DX does not have: zlib, libzip, nlohmann_json, tinyxml2, spdlog, ogg, vorbis.
# Usage: deps.sh <pandorydx-toolchain> <cxxrt inst folder> <sources folder> <install folder>   (GCC 13 on PATH)
set -e
SDK="$1"; CXXRT="$2"; SRC="$3"; OUT="$4"
[ -d "$SDK" ] && [ -d "$CXXRT" ] && [ -d "$SRC" ] && [ -n "$OUT" ] || { echo "usage: $0 <sdk> <cxxrt/inst> <src> <out>"; exit 1; }
HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "$OUT/.b"; OUT=$(cd "$OUT" && pwd)
export CMAKE_POLICY_VERSION_MINIMUM=3.5
b() { N=$1; shift
  { cmake -S "$SRC/$N" -B "$OUT/.b/$N" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$HERE/gcc13_armhf.cmake" -DPANDORY_SDK="$SDK" -DPANDORY_CXXRT="$CXXRT" \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$OUT" -DCMAKE_PREFIX_PATH="$OUT" -DCMAKE_FIND_ROOT_PATH="$OUT" -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF "$@" \
    && cmake --build "$OUT/.b/$N" -j4 && cmake --install "$OUT/.b/$N"; } > "$OUT/.$N.log" 2>&1 || { echo "FAILED $N"; tail -20 "$OUT/.$N.log"; exit 1; }
  echo "ok $N"; }
b zlib -DZLIB_BUILD_EXAMPLES=OFF; rm -f "$OUT"/lib/libz.so*
b json -DJSON_BuildTests=OFF & b tinyxml2 -Dtinyxml2_BUILD_TESTING=OFF & b spdlog -DSPDLOG_BUILD_EXAMPLE=OFF &
b ogg -DINSTALL_DOCS=OFF; b vorbis
b libzip -DZLIB_LIBRARY="$OUT/lib/libz.a" -DZLIB_INCLUDE_DIR="$OUT/include" -DENABLE_COMMONCRYPTO=OFF -DENABLE_GNUTLS=OFF -DENABLE_MBEDTLS=OFF -DENABLE_OPENSSL=OFF \
  -DENABLE_BZIP2=OFF -DENABLE_LZMA=OFF -DENABLE_ZSTD=OFF -DBUILD_TOOLS=OFF -DBUILD_REGRESS=OFF -DBUILD_OSSFUZZ=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOC=OFF
wait
echo "deps done"
