#!/usr/bin/env python3
# Summary of aslr.sh output: per benchmark and mode (randomisation on/off) the spread, and for the lowest runs the
# whole-run IPC, the events per 1000 instructions and the smallest interval's share of the median interval's
# instructions (well below 1: the process was not running for part of an interval, i.e. preempted).
# Usage: aslr-summary.py OUT_DIR
import collections, glob, os, re, statistics as st, sys

BASE = sys.argv[1]


def load(path):
    per = collections.defaultdict(collections.Counter)
    for line in open(path):
        p = line.strip().split(',')
        if line.startswith('#') or len(p) < 4:
            continue
        try:
            per[float(p[0])][p[3]] += float(p[1])
        except ValueError:
            pass
    times = sorted(per)[1:-1]  # drop the partial first and last intervals
    total = collections.Counter()
    for t in times:
        total.update(per[t])
    ins = [per[t]['instructions'] for t in times]
    return total, (min(ins) / st.median(ins) if ins else 0)


for bench in sorted(d for d in os.listdir(BASE) if os.path.isdir(os.path.join(BASE, d))):
    rows = {}
    for mode in ('on', 'off'):
        rows[mode] = []
        for f in glob.glob(f'{BASE}/{bench}/{mode}/res-*.txt'):
            r = int(re.findall(r'(\d+)', os.path.basename(f))[0])
            text = open(f).read().strip()
            if not text:
                continue
            total, gap = load(f'{BASE}/{bench}/{mode}/c-{r}.txt')
            rows[mode].append((float(text.split()[0]), r, total, gap))
    allres = [x[0] for m in rows for x in rows[m]]
    if not allres:
        continue
    med = st.median(allres)
    print(f'## {bench}')
    for mode, rs in rows.items():
        if not rs:
            continue
        v = sorted(x[0] / med for x in rs)
        print(f'  randomisation {mode}: {len(rs)} runs, spread {(v[-1] - v[0]) * 100:.2f}%, '
              f'below 0.99: {sum(x < 0.99 for x in v)}; lowest {" ".join(f"{x:.4f}" for x in v[:5])}')
        events = [k for k in rs[0][2] if k not in ('cycles', 'instructions')]
        print('    round  result   IPC   ' + '  '.join(e.split('.')[-1][:14].rjust(14) for e in events)
              + '  min-interval')
        srt = sorted(rs, key=lambda x: x[0])
        for res, r, t, gap in srt[:5] + srt[len(srt) // 2:len(srt) // 2 + 1]:
            i = t['instructions'] or 1
            print(f'    {r:5} {res / med:7.4f} {i / (t["cycles"] or 1):6.3f} '
                  + '  '.join(f'{t[e] / i * 1e3:14.4f}' for e in events) + f'  {gap:12.3f}')
