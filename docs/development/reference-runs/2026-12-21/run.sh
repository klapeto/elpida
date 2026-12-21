#!/bin/sh
cd "$(dirname "$0")"
date > session.start
./elpida-cli --iterations=10 --format=json --quiet --output=reference-20261221a.json > a.log 2>&1
./elpida-cli --iterations=10 --format=json --quiet --output=reference-20261221b.json > b.log 2>&1
date > session.end
