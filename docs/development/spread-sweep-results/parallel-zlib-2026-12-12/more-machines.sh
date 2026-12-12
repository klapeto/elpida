#!/bin/sh
# On a further machine: 120 s idle, then the tiled SVG test (tiled-svg-2026-12-12/run.sh in ~/tsvg), the parallel
# zlib test (run.sh in ~/tz), then 2 full runs of the current build (~/mtdesign/new/bin/elpida-cli, 60 s pause
# before each) for its compilation and tiled ray tracing results. Default machine settings.
sleep 120
(cd ~/tsvg && sh ./run.sh > run.out 2>&1)
(cd ~/tz && sh ./run.sh > run.out 2>&1)
cd ~/mtdesign || exit 1
: > runs.log
for r in 1 2; do
	sleep 60
	s=$(date +%T)
	./new/bin/elpida-cli --iterations=1 --format=json --quiet --output=result-new-$r.json > cli-new-$r.log 2>&1
	echo "$r new $s $(date +%T) exit $?" >> runs.log
done
touch ~/more-done
