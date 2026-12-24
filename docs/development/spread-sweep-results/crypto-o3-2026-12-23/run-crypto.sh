#!/bin/sh
# AES-256-GCM, ECDSA P-256 signing and SHA-256 single thread with OpenSSL at -O0 (base, as committed until the
# autotools.env.cmake fix) and at -O3 (o3, the fix), by the overlap method's tool (elpida-affinity-test: the full run's
# instances and arguments, 5 s per benchmark), pinned to PROCESSOR, REPEATS runs, the two builds alternated per
# benchmark. Detached, no logins until OUT/done exists. Usage: run-crypto.sh OUT PROCESSOR REPEATS BASE_BIN O3_BIN
OUT=$(realpath -m "$1"); P=$2; N=$3; BASE=$4; O3=$5
unset LD_PRELOAD
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
sleep 30
for f in AES-256-GCM ECDSA SHA-256; do
	for b in base o3; do
		case $b in
		base) d=$BASE ;;
		o3) d=$O3 ;;
		esac
		cd "$d" && LC_ALL=C ./elpida-affinity-test --no-detect --processor="$P" --repeats="$N" --filter="$f" \
			--csv="$OUT/$b-$f.csv" > "$OUT/$b-$f.txt" 2>&1
		echo "$b $f exit $? $(date +%T)" >> "$OUT/log"
	done
done
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
