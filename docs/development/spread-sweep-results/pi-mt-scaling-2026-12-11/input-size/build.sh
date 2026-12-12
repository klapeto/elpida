#!/bin/sh
# Test-only variants of the C++ Compilation benchmark with smaller compile inputs, built locally for aarch64 (Pi 4)
# and x86_64 (i3-330M) Linux from a copy of the source tree. Only Assets/CompilationBenchmarkSource.cpp differs:
#   full:     as committed (core + geometry + text)
#   geometry: without namespace app::text and RunText
#   core:     the core only (namespace std/ebs), without app::geometry, app::text, app and both Run* entry points
# Usage: ELPIDA_TOOLCHAIN=/mnt/Dev/toolchains/llvm-mingw build.sh <elpida source dir> <work dir>
set -e
SRC=$(readlink -f "$1"); W=$(readlink -f "$2"); T=${ELPIDA_TOOLCHAIN:-/mnt/Dev/toolchains/llvm-mingw}
export PATH="$T/bin:$PATH"
mkdir -p "$W/out"
rsync -a --delete --exclude '/apps/Elpida.Mobile' --exclude '/cmake-build-*' --exclude '/out' --exclude '/build' \
	--exclude '/install' --exclude '/cache' --exclude '/docs' --exclude '/windows' --exclude '/*.json' \
	--exclude '/perf.data*' "$SRC/" "$W/src/"
A=src/Benchmarks/Compilation/Assets/CompilationBenchmarkSource.cpp
cp "$W/src/$A" "$W/full.cpp"
# line numbers of the parts (checked against the committed file)
awk 'NR < 3753 || (NR > 3795 && NR < 3835)' "$W/full.cpp" > "$W/geometry.cpp"
head -n 3503 "$W/full.cpp" > "$W/core.cpp"
wc -l "$W/full.cpp" "$W/geometry.cpp" "$W/core.cpp"
for arch in aarch64 x86_64; do
	B="$W/build-$arch"
	cmake -S "$W/src" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release -DELPIDA_ENABLE_QT=OFF -DELPIDA_ENABLE_CLI=ON \
		-DCMAKE_SYSROOT="$T/$arch-linux-gnu" -DTARGET_PREFIX=$arch-linux-gnu- \
		-DCMAKE_TOOLCHAIN_FILE="$W/src/cmake-modules/llvm-cross.cmake" > "$W/configure-$arch.log" 2>&1
	for v in full geometry core; do
		cp "$W/$v.cpp" "$W/src/$A"
		cmake --build "$B" --target compilation-benchmarks > "$W/build-$arch-$v.log" 2>&1
		mkdir -p "$W/out/$arch/$v"
		cp "$(find "$B" -name compilation-benchmarks -type f -perm -u+x | head -1)" "$W/out/$arch/$v/"
	done
	cp "$W/full.cpp" "$W/src/$A"
done
