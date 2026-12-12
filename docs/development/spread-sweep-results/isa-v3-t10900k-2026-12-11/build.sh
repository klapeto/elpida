#!/bin/sh
# Builds the x86_64 Linux CLI and benchmarks twice from copies of the source tree: "base" as committed, "v3" with only
# the x86_64 -march parity flags replaced by -march=x86-64-v3 -mtune=generic (test-only variant, compiler flags only).
# The prebuilt LLVM libraries of the Compilation benchmark and libc++.a/compiler-rt stay at the baseline in both.
# Usage: ELPIDA_TOOLCHAIN=/mnt/Dev/toolchains/llvm-mingw build.sh <elpida source dir> <work dir>
set -e
SRC=$(readlink -f "$1"); W=$(readlink -f "$2"); T=${ELPIDA_TOOLCHAIN:-/mnt/Dev/toolchains/llvm-mingw}
export PATH="$T/bin:$PATH"
mkdir -p "$W"
for v in base v3; do
	rsync -a --delete --exclude '/apps/Elpida.Mobile' --exclude '/cmake-build-*' --exclude '/out' --exclude '/build' \
		--exclude '/install' --exclude '/cache' --exclude '/docs' --exclude '/windows' \
		--exclude '/*.json' --exclude '/perf.data*' "$SRC/" "$W/src-$v/"
done
sed -i 's/-march=x86-64 -mtune=generic -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 -mno-popcnt -mno-cx16/-march=x86-64-v3 -mtune=generic/' \
	"$W/src-v3/CMakeLists.txt"
grep -n 'march=x86-64' "$W/src-base/CMakeLists.txt" "$W/src-v3/CMakeLists.txt"
for v in base v3; do
	cmake -S "$W/src-$v" -B "$W/build-$v" -G Ninja -DCMAKE_BUILD_TYPE=Release -DELPIDA_ENABLE_QT=OFF -DELPIDA_ENABLE_CLI=ON \
		-DCMAKE_SYSROOT="$T/x86_64-linux-gnu" -DTARGET_PREFIX=x86_64-linux-gnu- \
		-DCMAKE_TOOLCHAIN_FILE="$W/src-$v/cmake-modules/llvm-cross.cmake" -DCMAKE_INSTALL_PREFIX="$W/install-$v" \
		> "$W/configure-$v.log" 2>&1
	cmake --build "$W/build-$v" --target install > "$W/build-$v.log" 2>&1
done
