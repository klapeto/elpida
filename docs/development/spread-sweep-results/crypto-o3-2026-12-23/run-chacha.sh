#!/bin/sh
# ChaCha20-Poly1305 (the AES-GCM replacement, OpenSSL -O3 no-asm) single thread by the overlap method's tool
# (elpida-affinity-test, the full run's instance, 5 s per run), pinned to PROCESSOR, REPEATS runs. Detached, no logins
# until OUT/done exists. Usage: run-chacha.sh OUT PROCESSOR REPEATS BIN
OUT=$(realpath -m "$1"); P=$2; N=$3; BIN=$4
unset LD_PRELOAD
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
sleep 30
cd "$BIN" && LC_ALL=C ./elpida-affinity-test --no-detect --processor="$P" --repeats="$N" --filter=ChaCha20 \
	--csv="$OUT/chacha.csv" > "$OUT/chacha.txt" 2>&1
echo "exit $? $(date +%T)" >> "$OUT/log"
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
