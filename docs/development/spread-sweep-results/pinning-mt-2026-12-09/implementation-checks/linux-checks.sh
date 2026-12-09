#!/bin/sh
# Behaviour checks of the pinning implementation (ProcessorWaker): wall time, fallback, repeated pinned runs.
# Run as root (the fallback check uses a transient systemd scope with AllowedCPUs, a cgroup cpuset like Android's).
cd /tmp/pincheck
A="--index=5 --config=1024 --config=6 --concurrency-mode=ChunkInput"
t() { s=$(date +%s.%N); "$@" > out.txt 2>&1; e=$?; echo "$(echo "$(date +%s.%N) - $s" | bc | cut -c1-5) s exit $e $(tr '\n' ' ' < out.txt)"; }
echo "# wall time, ray tracing 3 s"
for r in 1 2 3; do for exe in image-ci image-new; do
	echo "$exe unpinned: $(t ./$exe $A --microtask-duration=3)"
	echo "$exe pinned: $(t ./$exe $A --microtask-duration=3 --pin-threads)"
done; done
echo "# fallback: cgroup cpuset CPUs 0-3"
for exe in image-ci image-new; do
	echo "$exe unpinned, CPUs 0-3: $(t systemd-run --quiet --scope -p AllowedCPUs=0-3 ./$exe $A --microtask-duration=3)"
	echo "$exe pinned, CPUs 0-3: $(t systemd-run --quiet --scope -p AllowedCPUs=0-3 ./$exe $A --microtask-duration=3 --pin-threads)"
done
echo "# 30 pinned runs, ray tracing 1 s"
for r in $(seq 30); do echo "$r $(t ./image-new $A --microtask-duration=1 --pin-threads)"; done
