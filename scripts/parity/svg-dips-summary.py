#!/usr/bin/env python3
# Summary of svg-dips-aslr.sh output: spread per mode (address randomisation on / off) and the counters of the lowest
# runs (IPC, 4K aliasing, share of uops from the DSB, DSB-to-MITE switch penalty). See run-to-run-spread.md (SVG).
import sys
BASE = sys.argv[1] if len(sys.argv) > 1 else 'big'  # the directory with on/ and off/ (svg-dips-aslr.sh output)
import glob,re,collections,statistics as st,sys
EV=['ld_blocks_partial.address_alias','idq.dsb_uops','idq.mite_uops','dsb2mite_switches.penalty_cycles']
allrows={}
for d in ('on','off'):
    rows=[]
    for f in glob.glob(f'{BASE}/{d}/fe-*.txt'):
        r=int(re.findall(r'(\d+)',f)[-1])
        ps=[l.split(',') for l in open(f) if not l.startswith('#') and len(l.split(','))>3]
        times=sorted(set(p[0] for p in ps),key=float)[1:-1]
        t=collections.Counter()
        for p in ps:
            if p[0] in times:
                try: t[p[3]]+=float(p[1])
                except: pass
        res=open(f'{BASE}/{d}/res-{r}.txt').read().strip()
        if res: rows.append((float(res),r,t))
    allrows[d]=rows
m=st.median(x[0] for d in allrows for x in allrows[d])
for d,rows in allrows.items():
    rs=sorted(x[0]/m for x in rows)
    print(f"== ASLR {d}: {len(rows)} runs, spread {(rs[-1]-rs[0])*100:.2f}%, below 0.995: {sum(x<0.995 for x in rs)}, below 0.99: {sum(x<0.99 for x in rs)}; lowest {' '.join(f'{x:.4f}' for x in rs[:6])}")
    print("   run result  IPC   alias/1k  dsb%   switch-pen/1k")
    srt=sorted(rows)
    for res,r,t in srt[:6]+srt[len(srt)//2:len(srt)//2+2]:
        i=t['instructions']; dsb=t['idq.dsb_uops']/(t['idq.dsb_uops']+t['idq.mite_uops'])*100
        print(f"   {r:3} {res/m:.4f} {i/t['cycles']:.3f} {t[EV[0]]/i*1e3:8.3f} {dsb:6.2f} {t[EV[3]]/i*1e3:8.3f}")
