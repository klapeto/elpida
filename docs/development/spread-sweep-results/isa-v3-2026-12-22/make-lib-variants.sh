#!/bin/sh
# Test-only copies of the base and v3 source trees with every library switch that keeps a library on its plain C code
# reversed ("-lib" variants), for the A/B of the ISA-level question with the libraries' own SIMD/asm paths:
#   - Box2D: BOX2D_DISABLE_SIMD removed (SSE2 4-wide solver; 8-wide AVX2 when __AVX2__)
#   - stb_image: STBI_NO_SIMD removed (its SSE2 IDCT and colour conversion)
#   - dr_flac: DR_FLAC_NO_SIMD removed (SSE2; SSE4.1 when __SSE4_1__). Elpida's leading-zero count replacement stays.
#   - libpng: PNG_HARDWARE_OPTIMIZATIONS ON (its Intel SSE filter code; SSE4.1 variant when __SSE4_1__)
#   - OpenSSL: no-asm removed (its perlasm code, chosen at run time by cpuid: AES-NI, AVX2, ...)
#   - mimalloc: MI_OPT_SIMD=1 (its AVX2 bitmap code when __AVX2__)
#   - Stockfish: USE_POPCNT USE_PEXT in the v3 copy only (its Makefile's x86-64-bmi2 build; the baseline has neither)
#   - musl-lite: musl 1.2.5's x86_64 asm/inline-asm files (src/string/x86_64, src/math/x86_64) replace the C files of
#     the same name (memcpy, memmove, memset, sqrt, sqrtf, lrint, fabs, fma, the x87 long double functions, ...)
# Usage: make-lib-variants.sh <out/claude> <musl-1.2.5 source dir>
set -e
W=$(readlink -f "$1"); MUSL=$(readlink -f "$2")
for v in base v3; do
	D=$W/isa-$v-lib
	rm -rf "$D"
	rsync -a --exclude /out "$W/isa-$v/" "$D/"
	sed -i '/target_compile_definitions(box2d PUBLIC BOX2D_DISABLE_SIMD)/d' "$D/extern/CMakeLists.txt"
	sed -i 's/set(PNG_HARDWARE_OPTIMIZATIONS OFF CACHE BOOL "" FORCE)/set(PNG_HARDWARE_OPTIMIZATIONS ON CACHE BOOL "" FORCE)/' "$D/extern/CMakeLists.txt"
	sed -i 's/ no-asm / /' "$D/cmake-modules/openssl.cmake"
	sed -i '/#define STBI_NO_SIMD/d' "$D/src/Benchmarks/Image/StbImage.c"
	sed -i '/#define DR_FLAC_NO_SIMD/d' "$D/src/Benchmarks/Audio/DrFlac.c"
	echo 'target_compile_definitions(mimalloc PRIVATE MI_OPT_SIMD=1)' >> "$D/src/Mimalloc/CMakeLists.txt"
	if [ $v = v3 ]; then
		sed -i 's/target_compile_definitions(stockfish PUBLIC IS_64BIT PRIVATE NDEBUG)/target_compile_definitions(stockfish PUBLIC IS_64BIT PRIVATE NDEBUG USE_POPCNT USE_PEXT)/' "$D/extern/CMakeLists.txt"
	fi
	mkdir -p "$D/src/Musl/src/math/x86_64" "$D/src/Musl/src/string/x86_64"
	cp "$MUSL"/src/math/x86_64/* "$D/src/Musl/src/math/x86_64/"
	cp "$MUSL"/src/string/x86_64/* "$D/src/Musl/src/string/x86_64/"
	python3 - "$D/src/Musl/CMakeLists.txt" <<'EOF'
import sys
p = sys.argv[1]; s = open(p).read()
a = "add_library(musl-lite OBJECT ${MUSL_SOURCES})"
assert a in s
s = s.replace(a, '''# TEST-ONLY (isa-*-lib): musl 1.2.5's x86_64 asm and inline-asm files replace the C files of the same name
if (ARCH STREQUAL "x86_64")
    enable_language(ASM)
    file(GLOB MUSL_ARCH_SOURCES src/math/x86_64/*.c src/math/x86_64/*.s src/string/x86_64/*.s)
    foreach (A ${MUSL_ARCH_SOURCES})
        get_filename_component(N ${A} NAME_WE)
        get_filename_component(D ${A} DIRECTORY)
        get_filename_component(D ${D} DIRECTORY)
        list(REMOVE_ITEM MUSL_SOURCES ${D}/${N}.c)
    endforeach ()
    list(APPEND MUSL_SOURCES ${MUSL_ARCH_SOURCES})
endif ()
''' + a)
open(p, "w").write(s)
EOF
	echo "== $v-lib"; diff -r "$W/isa-$v" "$D" --exclude out -q || true
done
