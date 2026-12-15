#!/bin/bash
# The night chain of 2026-12-15: waits for hybrid-mt.sh (started separately, 6 rounds) to finish, then runs
# hybrid-st.sh (5 repeats) and hybrid-full.sh (5 runs). Run from the package's bin directory.
# Usage: chain.sh DIR   (DIR = this record's directory)
D=$(realpath "$1")
until [ -e "$D/mt/done" ]; do sleep 30; done
date > "$D/st-start.txt"
"$D/hybrid-st.sh" "$D/st" 5 > "$D/st.log" 2>&1
date > "$D/full-start.txt"
"$D/hybrid-full.sh" "$D/full" 5 > "$D/full.log" 2>&1
date > "$D/chain-end.txt"
