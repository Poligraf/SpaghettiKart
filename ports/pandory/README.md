# Building SpaghettiKart for the Pandory DX

1. `git submodule update --init libultraship torch` (and torch's own submodules for step 5). `build.sh` applies `libultraship-pandory.patch`.
2. GCC 13.3 for armhf on `PATH`, and a static libstdc++ 13 for the device's glibc: `cxxrt.sh`.
   (GCC 6.3 cannot build this: the engine is C++20.)
3. Libraries: `sh deps.sh <pandorydx-toolchain> <cxxrt>/inst <sources> <out>` (versions: zlib 1.3.1, libzip 1.11.4,
   nlohmann json 3.12.0, tinyxml2 11.0.0, spdlog 1.16.0, ogg 1.3.5, vorbis 1.3.7). Copy the Khronos headers `GLES2/` and `KHR/` into `<out>/include`.
4. `sh build.sh device` (or `host` for a PC build of the same code). Paths come from the environment, see the script.
5. Game data, on the PC, from your own ROM: build `torch/` for the PC, then in a copy of this tree
   `torch o2r <rom>.z64 --additional-files meta/mods.toml` (mk64.o2r) and `torch pack assets spaghetti.o2r o2r`.

Switches (environment): `SPAGHETTIKART_FRAMESKIP` (0-4, default 1), `SPAGHETTIKART_PROFILE=1`, `SPAGHETTIKART_SCREENS=1` (live
trackside screens: reads the picture back from the GPU every frame), `SPAGHETTIKART_SPRITES_MB` (default 12), `SPAGHETTIKART_VBLANK=0` (a timer and not the display's refresh),
`SPAGHETTIKART_DEBUG=1` (the log and the timing lines, like the file `debug` in the game folder). For comparisons: `SPAGHETTIKART_VBO=1` (a buffer object filled for every
draw), `SPAGHETTIKART_TRI_CACHE=0` (the triangle state worked out for every triangle), `SPAGHETTIKART_SHADER_WRAP=1` (the N64's wrap in every shader), `SPAGHETTIKART_PACE=0` and `SPAGHETTIKART_WINDOW=1` (tests).

`sh build.sh device-test` is the device build with the test hooks (`tests/state_probe.c`, `tests/track_jump.cpp`).

The released binary is a profile-guided build: `sh tests/shim.sh && sh pgo.sh gen && sh pgo.sh train && sh pgo.sh use` (the training plays every Grand Prix track with one and with two players, 32 races, under qemu and needs `mk64.o2r` in `$DATA`). `tests/compare_builds.py` checks that two builds draw the same and compares their cost (two builds round differently, so a CPU-driven race can drift apart after a while: Sherbet Land does).

## Why it is fast enough

- The launcher sets the GPU to 480 MHz; the system leaves it at 200. Two players on Toad's Turnpike, on the cabinet: `present` 18 -> 7.5 ms.
- `interpreter.cpp`: the state of a triangle is worked out after a command that can change it, not for every triangle; vertices carry colours as bytes.
- `gfx_opengl.cpp`: uniforms and attributes are sent when they change (one picture: 2147 -> 808 GL calls), vertices are read where they are, and the shaders wrap and
  clamp only where the combiner's formula can leave 0 to 1.
- `pandory_port.cpp`, `vblank.c`: a picture every second refresh of the display (59.52 Hz, so 29.76 pictures a second).

## Tests

- `tests/pictures_test.py`: two PC builds play the same races side by side, every picture is compared. Run it after any change to the renderer; with `ENVB=SPAGHETTIKART_TRI_CACHE=0 FROM=1`
  it also proves the list of commands that keep the triangle state (a command wrongly in that list fails it).
- `tests/tracks_test.py` (every track, one or two players, PC or qemu), `tests/stop_test.py` (asked to stop at any moment, the game ends by itself), `tests/buttons_test.py` (every cabinet button in the real game, PC build), `tests/mixer_test.sh` (sound mixer, NEON
  against SSE2), `tests/vblank_preload.c` (a display of 59.52 Hz for the PC), `tests/shim.sh` (scripted keys, screenshots, fake GL for qemu).
- `sh build.sh host-asan` and `host-tsan`: the PC build with checks for memory errors and for data races.
