#!/bin/sh
# Pentium 4 Prescott (3.0 GHz, HT, 32-bit, Debian 12 i386): RUNS full runs of the i386 Linux build, as a user runs
# them, REST idle seconds before each. Layout: ~/elpida/bin (elpida-cli and Benchmarks/). Writes ~/elpida/full-N.json
# and ~/elpida/full.log, touches ~/elpida/full-done.
# Usage: nohup sh run-full.sh RUNS [REST] &
N=$1; REST=${2:-60}
cd ~/elpida/bin || exit 1
rm -f ../full-done
for run in $(seq "$N"); do
	sleep "$REST"
	echo "run $run start $(date +%T)" >> ../full.log
	LC_ALL=C ./elpida-cli --format=json --quiet --output="../full-$run.json" >> ../full.log 2>&1
	echo "run $run end $(date +%T) exit $?" >> ../full.log
done
touch ../full-done
