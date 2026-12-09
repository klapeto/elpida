#!/usr/bin/env python3
"""Synthetic background CPU load for benchmark tests: THREADS processes, each busy for DUTY of every PERIOD seconds
(busy-looping, then sleeping), with no affinity (the OS places them), until killed.
DUTY 1 is a process that never sleeps (a stuck process); e.g. 2 0.5 0.2 is two processes busy half of every 200 ms
(bursty, like a scanner or an indexer). Start it in its own process group (setsid) and stop it by killing the group
(Python 3.14 starts the workers from a forkserver, so they are not its direct children).
Usage: bgload.py THREADS DUTY PERIOD
"""
import multiprocessing
import sys
import time


def worker(duty, period):
    while True:
        start = time.monotonic()
        while time.monotonic() - start < duty * period:
            pass
        rest = period - (time.monotonic() - start)
        if rest > 0:
            time.sleep(rest)


def main():
    threads, duty, period = int(sys.argv[1]), float(sys.argv[2]), float(sys.argv[3])
    processes = [multiprocessing.Process(target=worker, args=(duty, period), daemon=True) for _ in range(threads)]
    for p in processes:
        p.start()
    for p in processes:
        p.join()


if __name__ == "__main__":
    main()
