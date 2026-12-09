#!/bin/bash
export WINEPREFIX=$HOME/elpida-tests/wineprefix WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
W=$HOME/elpida-tests/proton/bin/wine64
cd $HOME/elpida-ci/1256-win/x
{ date; uptime; cat /sys/devices/system/cpu/intel_pstate/no_turbo /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor; $W --version; who; } > $HOME/wine-full/setup.txt 2>&1
sleep 180
date > $HOME/wine-full/start.txt
$W ./elpida-cli.exe --iterations=10 --format=json --quiet --output=$HOME/wine-full/t10900k-wine.json > $HOME/wine-full/cli.log 2>&1
date > $HOME/wine-full/end.txt
