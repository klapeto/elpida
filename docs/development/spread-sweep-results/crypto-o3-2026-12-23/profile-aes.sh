#!/bin/sh
# AES-256-GCM with OpenSSL at -O0 and -O3 on a 13600K P-core (CPU 0) and E-core (CPU 12), 10 s each: result, a flat
# cycle profile by symbol, and top-down/stall counters per core type. Needs perf_event_paranoid <= 0 (user space only
# is enough with <= 2). Usage: profile-aes.sh OUT BASE_BIN O3_BIN
OUT=$(realpath -m "$1"); BASE=$2; O3=$3
unset LD_PRELOAD
mkdir -p "$OUT"
echo "build,cpu,result" > "$OUT/results.csv"
for cpu in 0 12; do
	if [ $cpu = 0 ]; then pmu=cpu_core; else pmu=cpu_atom; fi
	for b in base o3; do
		if [ $b = base ]; then d=$BASE; else d=$O3; fi
		cd "$d"
		r=$(perf record -q -e $pmu/cycles/u -o "$OUT/$b-$cpu.data" ./Benchmarks/encryption-benchmarks --index=4 \
			--affinity=$cpu --microtask-duration=10 --format=json 2>/dev/null | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$b,$cpu,$r" >> "$OUT/results.csv"
		perf report -i "$OUT/$b-$cpu.data" --stdio --sort symbol --percent-limit 0.5 2>/dev/null > "$OUT/$b-$cpu.txt"
		perf stat -x, -o "$OUT/$b-$cpu.stat" -e $pmu/cycles/u,$pmu/instructions/u,$pmu/mem-loads/u,$pmu/mem-stores/u \
			--topdown 2>/dev/null ./Benchmarks/encryption-benchmarks --index=4 --affinity=$cpu --microtask-duration=5 \
			--format=json > /dev/null 2>&1 || perf stat -x, -o "$OUT/$b-$cpu.stat" -e $pmu/cycles/u,$pmu/instructions/u \
			./Benchmarks/encryption-benchmarks --index=4 --affinity=$cpu --microtask-duration=5 --format=json > /dev/null 2>&1
	done
done
touch "$OUT/done"
