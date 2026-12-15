#!/bin/bash
# Hybrid CPU (i5-13600K): full runs as a user runs them (elpida-cli, default machine settings: turbo on, powersave
# governor, balanced profile), REST idle seconds before each. Run from the package's bin directory.
# Writes OUT/full-N.json; touches OUT/done.
# Usage: hybrid-full.sh OUT RUNS   (env REST, default 120)
OUT=$(realpath -m "$1"); N=$2; REST=${REST:-120}
mkdir -p "$OUT"
for run in $(seq "$N"); do
	sleep "$REST"
	LC_ALL=C ./elpida-cli --format=json --quiet --output="$OUT/full-$run.json"
done
touch "$OUT/done"
