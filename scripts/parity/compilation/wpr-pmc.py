#!/usr/bin/env python3
# Totals of Windows hardware counters per process, from a WPR trace with PMC values at every context switch
# (wpr-pmc.wprp, decoded with `tracerpt trace.etl -o trace.xml -of XML -y -lr`). Each CSwitch event carries the
# counters of its processor; the difference from the previous CSwitch on the same processor belongs to the thread
# switched out (OldThreadId), and thread events map threads to processes. The time from a processor's last switch to
# the end of the trace is not counted, so compare ratios (IPC, misses per 1000 instructions), not totals.
# Counter order: with wpr-pmc.wprp's four counters (InstructionRetired, UnhaltedCoreCycles, LLCReference, LLCMisses)
# Windows writes them as instructions, LLC misses, LLC references, cycles (i9-10900K, Windows 10 22H2, 2026-12-08:
# found with two-counter traces, which keep the profile's order: instructions 18.93e9 with cycles 18.68e9, and with
# LLC misses 10.2e6, for 3 s of single-thread compilation).
# Usage: wpr-pmc.py trace.xml [PROCESS_NAME_PART]   (default: compilation-benchmarks)
import sys
import xml.etree.ElementTree as ET

NS = "{http://schemas.microsoft.com/win/2004/08/events/event}"
NAMES = ("instructions", "llc_misses", "llc_references", "cycles")
WRAP = 1 << 48

path = sys.argv[1]
want = sys.argv[2] if len(sys.argv) > 2 else "compilation-benchmarks"
thread_process = {}
process_name = {}
last = {}	# processor -> counters at its last CSwitch
totals = {}	# thread -> summed deltas
switches = {}

for _, ev in ET.iterparse(path):
	if ev.tag != NS + "Event":
		continue
	system = ev.find(NS + "System")
	opcode = ev.find(NS + "RenderingInfo/" + NS + "Opcode")
	opcode = opcode.text if opcode is not None else ""
	data = {d.get("Name"): (d.text or "").strip() for d in ev.iter(NS + "Data")}
	if "TThreadId" in data and "ProcessId" in data:
		thread_process[int(data["TThreadId"], 16)] = int(data["ProcessId"], 16)
	if "ImageFileName" in data and "ProcessId" in data:
		process_name[int(data["ProcessId"], 16)] = data["ImageFileName"]
	if opcode == "CSwitch":
		pmc = system.find(NS + "PmcCounters")
		if pmc is not None:
			values = [int(c.text, 16) for c in pmc]
			cpu = int(system.find(NS + "Execution").get("ProcessorID"))
			old = int(data["OldThreadId"], 16)
			if cpu in last:
				delta = [(v - p) % WRAP for v, p in zip(values, last[cpu])]
				acc = totals.setdefault(old, [0] * len(values))
				for i, d in enumerate(delta):
					acc[i] += d
				switches[old] = switches.get(old, 0) + 1
			last[cpu] = values
	ev.clear()

per_process = {}
for tid, acc in totals.items():
	pid = thread_process.get(tid)
	name = process_name.get(pid, "?")
	if want.lower() not in name.lower():
		continue
	p = per_process.setdefault(pid, [0] * len(acc) + [0, 0])
	for i, v in enumerate(acc):
		p[i] += v
	p[len(acc)] += 1
	p[len(acc) + 1] += switches[tid]

for pid, p in per_process.items():
	ins, mis, ref, cyc = p[:4]
	if not (ref >= mis and 0.2 < ins / cyc < 6):
		print(f"pid {pid}: counter order check failed: {p[:4]}", file=sys.stderr)
	print(f"pid {pid} {process_name.get(pid)} threads {p[4]} switches {p[5]}: "
		+ " ".join(f"{n} {v}" for n, v in zip(NAMES, p[:4]))
		+ f" | IPC {ins / cyc:.3f} LLC refs/1000 ins {1000 * ref / ins:.2f} LLC misses/1000 ins {1000 * mis / ins:.3f}"
		+ f" miss ratio {mis / ref:.3f}")
