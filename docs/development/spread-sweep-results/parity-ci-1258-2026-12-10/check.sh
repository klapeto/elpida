#!/bin/sh
# Parity checks on the CI packages of one build: report on every benchmark executable of every target, compare Linux
# against Android per architecture, and count the memcpy call sites in the Compilation executables.
# Layout under DIR (as unpacked from the GitLab artifacts):
#   pkg/<triple>/bin/Benchmarks/<group>-benchmarks          Linux CLI packages
#   pkg/<triple>/Benchmarks/<group>-benchmarks.exe          Windows CLI packages
#   pkg/android/lib/<abi>/lib<group>-benchmarks.so          the APK, unzipped
# Usage: ELPIDA_TOOLCHAIN=/mnt/Dev/toolchains/llvm-mingw check.sh DIR
cd "$1" || exit 1
P=$(dirname "$(readlink -f "$0")")/../../../../scripts/parity/disasm-parity.py
groups="compilation compression encryption image math memory stdlib web"
targets="x86_64-linux-gnu i386-linux-gnu aarch64-linux-gnu arm-linux-gnueabihf riscv64-linux-gnu x86_64-w64-mingw32
	i386-w64-mingw32 aarch64-w64-mingw32 android-x86_64 android-arm64-v8a android-armeabi-v7a"
bin() {
	case $1 in
	android-*) echo "pkg/android/lib/${1#android-}/lib$2-benchmarks.so" ;;
	*w64-mingw32) echo "pkg/$1/Benchmarks/$2-benchmarks.exe" ;;
	*) echo "pkg/$1/bin/Benchmarks/$2-benchmarks" ;;
	esac
}
mkdir -p report compare
for t in $targets; do
	for g in $groups; do
		while [ "$(jobs -r | wc -l)" -ge 12 ]; do sleep 1; done
		python3 "$P" --max-functions 200000 report "$(bin $t $g)" > "report/$t.$g.txt" 2>&1 &
	done
done
for pair in "x86_64-linux-gnu android-x86_64" "aarch64-linux-gnu android-arm64-v8a" \
		"arm-linux-gnueabihf android-armeabi-v7a"; do
	set -- $pair
	for g in $groups; do
		while [ "$(jobs -r | wc -l)" -ge 12 ]; do sleep 1; done
		python3 "$P" --max-functions 200000 compare "$(bin $1 $g)" "$(bin $2 $g)" > "compare/$1.$g.txt" 2>&1 &
	done
done
wait
# memcpy call sites (direct calls and tail calls; armv7 also __aeabi_memcpy*, i386 Windows _memcpy)
for t in $targets; do
	f=$(bin $t compilation)
	n=$("$ELPIDA_TOOLCHAIN/bin/llvm-objdump" -d --no-show-raw-insn "$f" | grep -E "<_?(__aeabi_)?memcpy[0-9]*(@plt)?>" |
		grep -cvE "^[0-9a-f]+ <")
	echo "$t $n"
done > memcpy-call-sites.txt
