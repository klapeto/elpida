#!/bin/sh
# Provisional single-thread base scores of the 12 benchmarks added with the final set, as implemented in the
# repository (build of the working tree, 2026-12-13): CPU 0, 10 s, 3 rounds, the order rotated each round, 10 s pause
# after each run. Default machine settings, as the other provisional base scores (input-pool-2026-12-12/run-base.sh).
# Layout: ~/pfinal/bin/*-benchmarks.
cd ~/pfinal || exit 1
echo "round,benchmark,start,result" > base-results.csv
one() {	# name executable index
	s=$(date +%T)
	r=$(LC_ALL=C ./bin/$2-benchmarks --index=$3 --affinity=0 --microtask-duration=10 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$s,$r" >> base-results.csv
	sleep 10
}
set -- "sha256 encryption 6" "aes-gcm encryption 4" "ecdsa encryption 5" "png image 7" "jpeg image 8" "photo-filters image 9" \
	"spectrogram math 5" "physics math 6" "routes math 7" "flac audio 0" "sqlite database 0" "javascript scripting 0"
for round in 1 2 3; do
	k=$(( (round - 1) * 4 )); i=0
	while [ $i -lt 12 ]; do
		j=$(( (i + k) % 12 + 1 )); eval "x=\${$j}"
		one $x; i=$((i + 1))
	done
done
touch base-done
