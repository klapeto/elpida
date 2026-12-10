#!/bin/sh
# CI Android vs local Android vs CI Linux, C++ Compilation, on the 10900K (Ubuntu 26.04, stock: turbo on, powersave).
# The Android benchmarks are static executables and run on x86_64 Linux as they are.
# Layout: /tmp/agap/{linux,ci,local}/Benchmarks/compilation-benchmarks
#   linux: CI build 1256, x86_64 Linux CLI package
#   ci:    CI build 1257 APK, lib/x86_64/libcompilation-benchmarks.so
#   local: local build of 8f81e8f6 (llvm-mingw clang 21.1.8, sysroot x86_64-linux-android29, LLVM libraries
#          rebuilt 2026-11-17 without -fno-builtin)
# Usage: run.sh ROUNDS > results.csv
N=${1:-3}
echo "round,build,mode,result"
r=1
while [ $r -le $N ]; do
	for v in linux ci local; do
		for m in CopyInput None; do
			x=$(cd /tmp/agap/$v && ./Benchmarks/compilation-benchmarks --index=0 --concurrency-mode=$m \
				--microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
			echo "$r,$v,$m,$x"
		done
	done
	r=$((r + 1))
done
