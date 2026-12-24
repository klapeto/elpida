#!/bin/sh
# OpenSSL at -O0 (base, as committed), at -O3 (base-o3, make-o3-variant.sh) and with its asm (base-lib): AES-256-GCM,
# ECDSA P-256 signing and SHA-256, single thread on CPU 2, ROUNDS rounds (default 7) with the build order rotated each
# round, plus perf stat cycles:u/instructions:u per run. Run in /tmp/isa on the 10900K set up as for ab-run.sh,
# perf_event_paranoid 0. Writes OUT/results.csv (round,build,name,result,cycles,instructions). Usage: crypto-ab.sh OUT [ROUNDS]
OUT=$1; N=${2:-7}
mkdir -p "$OUT"
echo "round,build,name,result,cycles,instructions" > "$OUT/results.csv"
sleep 10
set -- base base-o3 base-lib
for r in $(seq "$N"); do
	k=$(( (r - 1) % 3 )); order=""
	for i in 0 1 2; do j=$(( (k + i) % 3 + 1 )); eval "b=\${$j}"; order="$order $b"; done
	for b in $order; do
		for t in "aesgcm 4" "ecdsa 5" "sha256 6"; do
			set -- $t; name=$1; idx=$2
			cd /tmp/isa/$b/bin
			perf stat -x, -e cycles:u,instructions:u -o "$OUT/stat.tmp" ./Benchmarks/encryption-benchmarks --index=$idx \
				--affinity=2 --microtask-duration=3 --format=json > "$OUT/out.tmp" 2>/dev/null
			res=$(grep -o '"result":[0-9.e+-]*' "$OUT/out.tmp" | cut -d: -f2)
			cyc=$(grep cycles "$OUT/stat.tmp" | cut -d, -f1); ins=$(grep instructions "$OUT/stat.tmp" | cut -d, -f1)
			echo "$r,$b,$name,$res,$cyc,$ins" >> "$OUT/results.csv"
		done
		set -- base base-o3 base-lib
	done
done
rm -f "$OUT/stat.tmp" "$OUT/out.tmp"
touch "$OUT/done"
