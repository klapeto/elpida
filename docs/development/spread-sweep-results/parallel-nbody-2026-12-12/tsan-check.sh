#!/bin/sh
# Builds tsan-check.cpp with ParallelNBodySystem.cpp locally (system clang, ThreadSanitizer, -O2) into $1.
# Usage: tsan-check.sh <elpida repo> <output binary>
R=$1
clang++ -std=c++20 -O2 -g -Wno-deprecated-declarations -fsanitize=thread -I"$R/include" -I"$R/src/Benchmarks/Math" \
	"$R/docs/development/spread-sweep-results/parallel-nbody-2026-12-12/tsan-check.cpp" \
	"$R/src/Benchmarks/Math/ParallelNBodySystem.cpp" -o "$2"
