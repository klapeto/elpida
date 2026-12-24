#!/bin/sh
# Gracemont (13600K E-core, CPU 12) counters for AES-256-GCM with OpenSSL at -O0 and -O3: top-down level 1-2 slots
# (6 per cycle) and the load-blocking/machine-clear events. Needs perf_event_paranoid <= 2.
# Usage: counters-aes-e.sh OUT BASE_BIN O3_BIN
OUT=$(realpath -m "$1"); BASE=$2; O3=$3
unset LD_PRELOAD
mkdir -p "$OUT"
E="cycles,instructions,topdown_fe_bound.all,topdown_fe_bound.decode,topdown_fe_bound.cisc,topdown_fe_bound.branch_resteer,topdown_be_bound.all,topdown_be_bound.mem_scheduler,topdown_be_bound.register,topdown_be_bound.reorder_buffer,topdown_retiring.all,topdown_bad_speculation.all,ld_blocks.address_alias,ld_blocks.data_unknown,machine_clears.memory_ordering,machine_clears.disambiguation,mem_bound_stalls.load,uops_retired.ms"
EV=$(echo $E | tr , '\n' | sed 's|^|cpu_atom/|;s|$|/u|' | paste -sd,)
for b in base o3; do
	if [ $b = base ]; then d=$BASE; else d=$O3; fi
	cd "$d" && perf stat -x, -o "$OUT/$b-e.csv" -e "$EV" ./Benchmarks/encryption-benchmarks --index=4 --affinity=12 \
		--microtask-duration=5 --format=json > "$OUT/$b-e.json" 2>&1
done
