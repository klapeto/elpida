#!/usr/bin/env python3
"""Per-function profile of one process from a WPR PMC-sampled trace (wpr-sample.wprp, decoded by tracerpt to XML).

Each PmcCounterProf event is one sample (every N instructions or cycles) with an instruction pointer and a thread.
Threads map to processes through the Thread events, and the instruction pointer to a module through the Image
events of that process (or of the kernel, process 0). Inside the executable it maps to a function through the
symbol table, from `llvm-nm -n compilation-benchmarks.exe` (the COFF symbols, at the image's preferred base).

Prints the samples per thread (with the first and last sample time and the processors), then, like
`perf report --sort dso,sym`: samples, module and symbol, for the process whose image name contains NAME (default
compilation-benchmarks).
Usage: wpr-profile.py trace.xml nm.txt [NAME]
"""
import bisect
import sys
import xml.etree.ElementTree as ET
from collections import Counter

NS = "{http://schemas.microsoft.com/win/2004/08/events/event}"
TRACE_NS = "{http://schemas.microsoft.com/win/2004/08/events/trace}"
PREFERRED_BASE = 0x140000000


def number(text):
    text = text.strip()
    return int(text, 16) if text.lower().startswith("0x") else int(text)


def load_symbols(path):
    addresses, names = [], []
    with open(path, errors="replace") as f:
        for line in f:
            parts = line.split()
            if len(parts) == 3 and parts[1] in "tT":
                addresses.append(int(parts[0], 16))
                names.append(parts[2])
    return addresses, names


def main():
    trace, nm = sys.argv[1], sys.argv[2]
    name = sys.argv[3] if len(sys.argv) > 3 else "compilation-benchmarks"
    addresses, names = load_symbols(nm)

    process_names = {}
    thread_process = {}
    images = {}  # pid -> [(base, size, file)]
    samples = []  # (ip, tid)

    for _, element in ET.iterparse(trace):
        if element.tag != NS + "Event":
            continue
        rendering = element.find(NS + "RenderingInfo")
        if rendering is None:
            element.clear()
            continue
        event = rendering.findtext(TRACE_NS + "EventName")
        opcode = rendering.findtext(NS + "Opcode")
        data = {d.get("Name"): (d.text or "") for d in element.iter(NS + "Data")}
        if event == "PerfInfo" and opcode == "PmcCounterProf":
            processor = element.find(NS + "System").find(NS + "Execution").get("ProcessorID")
            time = element.find(NS + "System").find(NS + "TimeCreated").get("SystemTime")
            samples.append((number(data["InstructionPointer"]), number(data["ThreadId"]), int(processor), time))
        elif event == "Process" and opcode in ("Start", "DCStart"):
            process_names[number(data["ProcessId"])] = data.get("ImageFileName", "")
        elif event == "Thread" and opcode in ("Start", "DCStart"):
            thread_process[number(data["TThreadId"])] = number(data["ProcessId"])
        elif event == "Image" and opcode in ("Load", "DCStart"):
            images.setdefault(number(data["ProcessId"]), []).append(
                (number(data["ImageBase"]), number(data["ImageSize"]), data["FileName"].rsplit("\\", 1)[-1]))
        element.clear()

    pids = {pid for pid, image in process_names.items() if name in image}
    counts = Counter()
    threads = {}  # tid -> [samples, first time, last time, processors]
    total = 0
    for ip, tid, processor, time in samples:
        pid = thread_process.get(tid)
        if pid not in pids:
            continue
        total += 1
        thread = threads.setdefault(tid, [0, time, time, set()])
        thread[0] += 1
        thread[2] = time
        thread[3].add(processor)
        module = None
        for base, size, file in images.get(pid, []) + images.get(0, []):
            if base <= ip < base + size:
                module = (base, file)
                break
        if module is None:
            counts[("[unknown]", hex(ip))] += 1
        elif module[1].endswith(".exe") and name in module[1]:
            i = bisect.bisect_right(addresses, ip - module[0] + PREFERRED_BASE) - 1
            counts[(module[1], names[i] if i >= 0 else hex(ip))] += 1
        else:
            counts[(module[1], "")] += 1

    print(f"# samples {total} of {len(samples)} in processes {sorted(pids)}")
    for tid, (count, first, last, processors) in sorted(threads.items(), key=lambda t: -t[1][0]):
        print(f"# thread {tid}: {count} samples, {first} to {last}, processors {sorted(processors)}")
    for (module, symbol), count in counts.most_common():
        print(f"{count:8d}  {module:28s}  {symbol}")


if __name__ == "__main__":
    main()
