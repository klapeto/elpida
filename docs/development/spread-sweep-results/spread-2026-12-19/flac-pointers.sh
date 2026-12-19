#!/bin/sh
# FLAC decoding's low runs with the layout fixed (setarch -R, the same environment every run, pinned to CPU 2): which
# addresses do its hot buffers get in each run? uprobes on drflac_open_memory (pData: the input) and
# drflac_read_pcm_frames_s16 (pFlac: dr_flac's state with its decode buffers, malloc'd every iteration; pBufferOut:
# the output) record them on every iteration; perf stat counts 4K aliasing. Run as root from a package's bin/.
# Usage: flac-pointers.sh OUT N
# Output: OUT/run-<i>.txt: the result, then "pData pFlac pBufferOut count" per distinct triple; OUT/c-<i>.txt
# (perf stat); OUT/done.
OUT=$(realpath -m "$1"); N=$2
B=$(realpath Benchmarks/audio-benchmarks)
mkdir -p "$OUT"
perf probe -q -d 'probe_audio:*' 2>/dev/null
perf probe -q -x "$B" 'drflac_open_memory pData=%di:x64' || exit 1
perf probe -q -x "$B" 'drflac_read_pcm_frames_s16 pFlac=%di:x64 out=%dx:x64' || exit 1
for i in $(seq "$N"); do
	cd "$OUT" || exit 1
	env -i HOME=/root PATH=/usr/bin:/bin LC_ALL=C setarch "$(uname -m)" -R taskset -c 2 \
		perf stat -x, -o "c-$i.txt" -e cycles:u,instructions:u,ld_blocks_partial.address_alias:u \
		perf record -q -o "p-$i.data" -e 'probe_audio:*' \
		"$B" --index=0 --affinity=2 --microtask-duration=5 --format=json 2>/dev/null \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2 > "run-$i.txt"
	perf script -i "p-$i.data" -F event,trace 2>/dev/null | awk '
		/drflac_open_memory/ { for (k = 1; k <= NF; k++) if ($k ~ /^pData=/) d = substr($k, 7) }
		/drflac_read_pcm/ { f = ""; o = ""; for (k = 1; k <= NF; k++) { if ($k ~ /^pFlac=/) f = substr($k, 7); if ($k ~ /^out=/) o = substr($k, 5) }
			n[d " " f " " o]++ }
		END { for (t in n) print t, n[t] }' >> "run-$i.txt"
	rm -f "p-$i.data"
	cd - > /dev/null || exit 1
done
perf probe -q -d 'probe_audio:*'
touch "$OUT/done"
