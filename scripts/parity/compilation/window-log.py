#!/usr/bin/env python3
# Summary of window-log.sh output: per run, the threads' common overlap, the share of thread time outside it, the
# compile time inside vs outside it, the result recomputed from the overlap only, and whether compiles slow down
# within the overlap (mean compile time in its first vs last third). Usage: window-log.py OUT_DIR
import csv, glob, re, statistics as st, sys
d = sys.argv[1]
res = {(r['duration'], r['run']): float(r['result']) for r in csv.DictReader(open(f'{d}/results.csv')) if r['result']}
print("dur run threads overlap_s outside%  compile_in_s compile_out_s  out/in  result  overlap-only  result/overlap  first->last third")
summary = {}
for f in sorted(glob.glob(f'{d}/iter-*.txt'), key=lambda f: [int(x) for x in re.findall(r'(\d+)', f.split('/')[-1])]):
    dur, run = re.findall(r'iter-(\d+)-(\d+)', f)[0]
    threads = []
    for l in open(f):
        if l.startswith('ITER'):
            v = [int(x) / 1e9 for x in l.split()[1:]]
            threads.append((v[0], v[1], v[2:]))
    if not threads: continue
    o0 = max(t[0] for t in threads); o1 = min(t[1] for t in threads)
    tot = sum(t[1] - t[0] for t in threads); inside_t = len(threads) * max(0, o1 - o0)
    ins, outs, rates, thirds = [], [], [], ([], [])
    for s, e, ends in threads:
        prev = s; n_in = 0
        for x in ends:
            dt = x - prev
            if prev >= o0 and x <= o1:
                ins.append(dt); n_in += 1
                frac = (prev - o0) / (o1 - o0)
                if frac < 1 / 3: thirds[0].append(dt)
                elif frac >= 2 / 3: thirds[1].append(dt)
            else:
                outs.append(dt)
            prev = x
        inside = [x - p for p, x in zip([s] + ends, ends) if p >= o0 and x <= o1]
        if inside: rates.append(len(inside) / sum(inside))
    r = res.get((dur, run), float('nan'))
    ov = sum(rates)
    tr = st.mean(thirds[1]) / st.mean(thirds[0]) if thirds[0] and thirds[1] else float('nan')
    mi = st.mean(ins) if ins else float('nan'); mo = st.mean(outs) if outs else float('nan')
    print(f"{dur:>3} {run:>3} {len(threads):3} {o1 - o0:8.2f} {(1 - inside_t / tot) * 100:7.1f}%  {mi:10.3f} {mo:12.3f}  {mo / mi:6.3f}  {r:7.4g} {ov:10.4g}  {r / ov:10.4f}  {tr:8.4f}")
    summary.setdefault(dur, []).append((r, ov, tr))
for dur, v in sorted(summary.items(), key=lambda x: int(x[0])):
    print(f"duration {dur}: median result {st.median(x[0] for x in v):.4g}, median overlap-only {st.median(x[1] for x in v):.4g}, median result/overlap {st.median(x[0] / x[1] for x in v):.4f}, median last/first third {st.median(x[2] for x in v):.4f}")
