#!/bin/sh
# Test-only copy of the base source tree ("base-o3") where the autotools/Configure builds (OpenSSL; hwloc where it is
# built) get the build type's optimization flags: cmake-modules/autotools.env.cmake exports CFLAGS/CXXFLAGS from
# CMAKE_C_FLAGS/CMAKE_CXX_FLAGS only, and OpenSSL's Configure drops its default -O3 when CFLAGS is set, so the committed
# build compiles OpenSSL at -O0. Here CMAKE_<LANG>_FLAGS_RELEASE (-O3 -DNDEBUG in the CI's Release build) is appended.
# Nothing else changes (OpenSSL stays no-asm). Usage: make-o3-variant.sh <out/claude>
set -e
W=$(readlink -f "$1"); D=$W/isa-base-o3
rm -rf "$D"
rsync -a --exclude /out "$W/isa-base/" "$D/"
F=$D/cmake-modules/autotools.env.cmake
sed -i 's/    set(CFLAGS ${CMAKE_C_FLAGS})/    string(TOUPPER "${CMAKE_BUILD_TYPE}" BT)\n    set(CFLAGS "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${BT}}")/' "$F"
sed -i 's/    set(CXXFLAGS ${CMAKE_CXX_FLAGS})/    set(CXXFLAGS "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${BT}}")/' "$F"
diff -r "$W/isa-base" "$D" --exclude out || true
