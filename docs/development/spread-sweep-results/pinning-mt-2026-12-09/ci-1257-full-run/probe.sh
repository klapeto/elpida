cd /tmp/ci-pin/x/bin
setsid ./elpida-cli --quiet --output=/tmp/ci-pin/probe.json > /dev/null 2>&1 < /dev/null &
cli=$!
for i in $(seq 40); do
	sleep 1
	l=$(ps -o pid=,args= --ppid $cli | cut -c1-150)
	[ -n "$l" ] && { echo "t=${i}s $l"; p=$(echo "$l" | awk '{print $1; exit}'); for t in /proc/$p/task/*; do awk '/Cpus_allowed_list/{print $2}' $t/status; done | sort | uniq -c | tr '\n' ' '; echo; }
done
kill $cli; sleep 1; ps -eo pid,args | grep -v grep | grep -c "Benchmarks/"
rm -f /tmp/ci-pin/probe.json
