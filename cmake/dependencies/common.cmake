# =================== SSE2NEON ===================
# Downloaded once: file(DOWNLOAD) leaves an empty file when offline. Pinned, so that rebuilds get the same header.
set(SSE2NEON_DIR ${CMAKE_BINARY_DIR}/_deps/sse2neon)
if(NOT EXISTS "${SSE2NEON_DIR}/sse2neon.h")
  file(
    DOWNLOAD
    "https://raw.githubusercontent.com/DLTcollab/sse2neon/2272251cc3ad9cba8b8c47c4065811cfb396b802/sse2neon.h"
    "${SSE2NEON_DIR}/sse2neon.h"
    STATUS SSE2NEON_STATUS)
  list(GET SSE2NEON_STATUS 0 SSE2NEON_ERROR)
  if(SSE2NEON_ERROR)
    file(REMOVE "${SSE2NEON_DIR}/sse2neon.h")
    message(FATAL_ERROR "Downloading sse2neon.h failed: ${SSE2NEON_STATUS}")
  endif()
endif()

target_include_directories(${PROJECT_NAME} PRIVATE ${SSE2NEON_DIR})

# ================== SEMVER ===================
set(SEMVER_DIR ${CMAKE_BINARY_DIR}/_deps/semver)
if(NOT EXISTS "${SEMVER_DIR}/semver.hpp")
  file(
    DOWNLOAD
    "https://raw.githubusercontent.com/Neargye/semver/refs/tags/v1.0.0-rc/include/semver.hpp"
    "${SEMVER_DIR}/semver.hpp"
    STATUS SEMVER_STATUS)
  list(GET SEMVER_STATUS 0 SEMVER_ERROR)
  if(SEMVER_ERROR)
    file(REMOVE "${SEMVER_DIR}/semver.hpp")
    message(FATAL_ERROR "Downloading semver.hpp failed: ${SEMVER_STATUS}")
  endif()
endif()

target_include_directories(${PROJECT_NAME} PRIVATE ${SEMVER_DIR})

# =================== DRLibs ===================
FetchContent_Declare(
  dr_libs
  GIT_REPOSITORY https://github.com/mackron/dr_libs.git
  GIT_TAG da35f9d6c7374a95353fd1df1d394d44ab66cf01)
FetchContent_MakeAvailable(dr_libs)

target_include_directories(${PROJECT_NAME} PRIVATE ${dr_libs_SOURCE_DIR})

# =================== tomlplusplus ===================
include(FetchContent)
FetchContent_Declare(
  tomlplusplus
  GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
  GIT_TAG v3.4.0)
FetchContent_MakeAvailable(tomlplusplus)
target_link_libraries(${PROJECT_NAME} PRIVATE tomlplusplus::tomlplusplus)

# libultraship
# Removes MPQ/OTR support
set(EXCLUDE_MPQ_SUPPORT TRUE CACHE BOOL "")
set(ENABLE_EXP_AUTO_CONFIGURE_CONTROLLERS ON CACHE BOOL "")
target_compile_definitions(${PROJECT_NAME} PRIVATE EXCLUDE_MPQ_SUPPORT)

target_include_directories(
  ${PROJECT_NAME} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libultraship/include/libultraship)

add_subdirectory(libultraship ${CMAKE_BINARY_DIR}/libultraship)
if(PANDORY AND CMAKE_CROSSCOMPILING)
  # prism's CMakeLists.txt overwrites CMAKE_CXX_FLAGS and with it the toolchain file's flags
  target_compile_options(prism PRIVATE "SHELL:${CMAKE_CXX_FLAGS}")
endif()
add_dependencies(${PROJECT_NAME} libultraship)
target_link_libraries(${PROJECT_NAME} PRIVATE libultraship)

# Torch
option(USE_STANDALONE "Build as a standalone executable" OFF)
option(BUILD_STORMLIB "Build with StormLib support" OFF)

option(BUILD_SM64 "Build with Super Mario 64 support" OFF)
option(BUILD_MK64 "Build with Mario Kart 64 support" ON)
option(BUILD_SF64 "Build with Star Fox 64 support" OFF)
option(BUILD_FZERO "Build with F-Zero X support" OFF)
option(BUILD_MARIO_ARTIST "Build with Mario Artist support" OFF)
# Companion.cpp uses AudioManager unconditionally, so preserve Torch's ON
# default until its non-NAudio build is fixed upstream.
option(BUILD_NAUDIO "Build with NAudio support" ON)

if(NOT PANDORY) # the game data is made on a PC
  add_subdirectory(torch)
endif()
