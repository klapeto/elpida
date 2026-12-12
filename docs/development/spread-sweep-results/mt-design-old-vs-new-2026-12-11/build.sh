#!/bin/sh
# Builds the CLI of two commits locally with the same toolchain, for x86_64 and aarch64 Linux:
#   old: ba86d435 (= CI build 1254), the last commit before the multi-thread redesign: all 18 benchmarks also run
#        multi-thread (5 s each), unpinned
#   new: df580c38 (code as CI build 1259): multi-thread only compilation (60 s) and tiled ray tracing (30 s), pinned
# The sources come from git archive; the submodules (extern/*, unchanged between the two) are copied from the working
# tree into both. Usage: ELPIDA_TOOLCHAIN=/mnt/Dev/toolchains/llvm-mingw build.sh <elpida repo> <work dir>
set -e
R=$(readlink -f "$1"); W=$(readlink -f "$2"); T=${ELPIDA_TOOLCHAIN:-/mnt/Dev/toolchains/llvm-mingw}
export PATH="$T/bin:$PATH"
mkdir -p "$W"
for v in old:ba86d435 new:df580c38; do
	name=${v%%:*}; commit=${v#*:}
	rm -rf "$W/src-$name"; mkdir -p "$W/src-$name"
	git -C "$R" archive "$commit" | tar xf - -C "$W/src-$name"
	for m in $(git -C "$R" config --file .gitmodules --get-regexp path | awk '{print $2}'); do
		rsync -a --delete --exclude .git "$R/$m/" "$W/src-$name/$m/"
	done
done
for name in old new; do
	for arch in x86_64 aarch64; do
		cmake -S "$W/src-$name" -B "$W/build-$name-$arch" -G Ninja -DCMAKE_BUILD_TYPE=Release -DELPIDA_ENABLE_QT=OFF \
			-DELPIDA_ENABLE_CLI=ON -DCMAKE_SYSROOT="$T/$arch-linux-gnu" -DTARGET_PREFIX=$arch-linux-gnu- \
			-DCMAKE_TOOLCHAIN_FILE="$W/src-$name/cmake-modules/llvm-cross.cmake" \
			-DCMAKE_INSTALL_PREFIX="$W/install-$name-$arch" > "$W/configure-$name-$arch.log" 2>&1
		cmake --build "$W/build-$name-$arch" --target install > "$W/build-$name-$arch.log" 2>&1
	done
done
