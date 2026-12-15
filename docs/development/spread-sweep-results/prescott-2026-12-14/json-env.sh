#!/bin/sh
# Json Parsing alone (as json-layout.sh) without address randomization (setarch -R), the environment padded with a
# variable PAD of FROM, FROM+STEP, ... TO characters: moves the main stack by known byte offsets, everything else
# fixed. Writes OUT/results.csv: pad,result. Run from ~/elpida/bin.
# Usage: json-env.sh OUT FROM STEP TO
OUT=$1; mkdir -p "$OUT"; echo "pad,result" > "$OUT/results.csv"
for pad in $(seq "$2" "$3" "$4"); do
	p=$(head -c "$pad" /dev/zero | tr '\0' x)
	r=$(PAD="$p" LC_ALL=C setarch "$(uname -m)" -R ./Benchmarks/web-benchmarks --index=1 --microtask-duration=5 \
		--concurrency-mode=0 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$pad,$r" >> "$OUT/results.csv"
done
