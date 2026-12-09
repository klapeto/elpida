#!/system/bin/sh
# pinning-mt.sh for Android (adb shell), with the paused cores woken first: Android pauses idle big cores and
# --pin-threads fails on a paused core (EINVAL), so before every benchmark run 8 busy loops (no affinity) wake every
# CPU, the benchmark starts, and the loops are stopped RELEASE ms later (default 1000; the pinned workers are bound
# 500-700 ms after the start on the Galaxy S23), the same for both variants; the number of the benchmark's tasks
# bound to one CPU at that moment is recorded (on the Galaxy S23 16 when every pin took: two per CPU). While a benchmark runs, every 5 s each task's current CPU (/proc/PID/task/TID/stat field 39) is
# compared with its allowed CPUs, to see whether pins hold when the kernel wants to pause a core again.
# The same block as pinning-mt.sh: C++ Compilation (CopyInput, DC s) then Tiled 3D Ray Tracing (ChunkInput, 1024
# frame, 6x6 samples, DR s), after REST idle seconds, unpinned against --pin-threads, rounds alternating which goes
# first. Run from the directory holding Benchmarks/.
# Writes OUT/results.csv: variant,run,benchmark,start,result,cpus_idle,wake_ms,bound_at_release,error;
# OUT/placement.csv: variant,run,benchmark,time,tid,cpu,allowed (pinned and wrong placements visible);
# OUT/monitor.csv: time,battery_temp,cpu0_khz,cpu3_khz,cpu7_khz,nproc; touches OUT/done.
# Env: DC (60), DR (30), REST (120), RELEASE (1000), NOWAKE=1 (no busy loops: for a build whose benchmark wakes the
# cores itself, pinning-wake.patch; the bound tasks are still counted RELEASE ms after the start).
# Usage: pinning-wake.sh OUT RUNS
OUT=$1; N=$2; DC=${DC:-60}; DR=${DR:-30}; REST=${REST:-120}; RELEASE=${RELEASE:-1000}
mkdir -p "$OUT"
echo "variant,run,benchmark,start,result,cpus_idle,wake_ms,bound_at_release,error" > "$OUT/results.csv"
echo "variant,run,benchmark,time,tid,cpu,allowed" > "$OUT/placement.csv"
echo "time,battery_temp,cpu0_khz,cpu3_khz,cpu7_khz,nproc" > "$OUT/monitor.csv"
ms() { local u; read u _ < /proc/uptime; echo $(( ${u%.*} * 1000 + 10#${u#*.} * 10 )); }
( while [ ! -e "$OUT/done" ]; do
	echo "$(date +%s),$(dumpsys battery | grep -m1 '^  temperature:' | tr -dc 0-9),$(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq),$(cat /sys/devices/system/cpu/cpu3/cpufreq/scaling_cur_freq),$(cat /sys/devices/system/cpu/cpu7/cpufreq/scaling_cur_freq),$(nproc)" >> "$OUT/monitor.csv"
	sleep 5
done ) &
# Count the benchmark's tasks bound to a single CPU
bound() {
	local n=0 t a
	for t in /proc/$1/task/*; do
		a=$(grep Cpus_allowed_list "$t/status" 2>/dev/null); a=${a##*	}
		case "$a" in *[,-]*|"") ;; *) n=$((n + 1)) ;; esac
	done
	echo $n
}
placement() {	# variant run benchmark pid
	local t c a now=$(date +%s)
	for t in /proc/$4/task/*; do
		# field 39 (processor); after cutting up to the command name's ") ", field 3 (state) is $1, so 39 is $37
		c=$(awk '{ sub(/.*\) /, ""); print $37 }' "$t/stat" 2>/dev/null) || continue
		a=$(grep Cpus_allowed_list "$t/status" 2>/dev/null)
		echo "$1,$2,$3,$now,${t##*/},$c,${a##*	}" >> "$OUT/placement.csv"
	done
}
one() {	# variant run benchmark args...
	local variant=$1 run=$2 bench=$3; shift 3
	local pin=""; [ "$variant" = pinned ] && pin=--pin-threads
	local idle=$(nproc) loops="" i t0 t1 pid ts out r err="" next b
	t0=$(ms)
	if [ "$NOWAKE" != 1 ]; then
		for i in 1 2 3 4 5 6 7 8; do sh -c 'while :; do :; done' & loops="$loops $!"; done
		i=0; while [ "$(nproc)" -lt 8 ] && [ $i -lt 100 ]; do sleep 0.02; i=$((i + 1)); done
	fi
	t1=$(ms); ts=$(date +%s)
	"$@" $pin --format=json > "$OUT/out.txt" 2>&1 &
	pid=$!
	while [ $(( $(ms) - t1 )) -lt "$RELEASE" ]; do sleep 0.02; done
	b=$(bound $pid)
	[ -n "$loops" ] && { kill $loops 2>/dev/null; wait $loops 2>/dev/null; }
	next=$(( $(date +%s) + 5 ))
	while [ -d /proc/$pid ] && kill -0 $pid 2>/dev/null; do
		[ "$(date +%s)" -ge $next ] && { placement "$variant" "$run" "$bench" $pid; next=$((next + 5)); }
		sleep 0.5
	done
	wait $pid
	out=$(cat "$OUT/out.txt"); r=$(echo "$out" | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	[ -z "$r" ] && err=$(echo "$out" | tr ',\n' ';;')
	echo "$variant,$run,$bench,$ts,$r,$idle,$((t1 - t0)),$b,$err" >> "$OUT/results.csv"
}
block() {	# variant run
	sleep "$REST"
	one "$1" "$2" compilation ./Benchmarks/compilation-benchmarks --index=0 --concurrency-mode=CopyInput --microtask-duration=$DC
	one "$1" "$2" raytracing ./Benchmarks/image-benchmarks --index=5 --config=1024 --config=6 --concurrency-mode=ChunkInput --microtask-duration=$DR
}
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then block unpinned "$run"; block pinned "$run"; else block pinned "$run"; block unpinned "$run"; fi
done
touch "$OUT/done"
