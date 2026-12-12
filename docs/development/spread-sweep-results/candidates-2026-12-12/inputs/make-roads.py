#!/usr/bin/env python3
# Road graph for the route-finding candidate from an Overpass "out skel" JSON: nodes on the roads, an edge between
# consecutive nodes of each road (both directions; skel output has no oneway tags), the largest connected component
# kept, nodes renumbered in order of OSM id. Output text: "n m", n lines "lat lon" (1e-7 degrees), m lines "a b".
# Usage: make-roads.py <osm.json> <roads.txt>
import json, sys
d = json.load(open(sys.argv[1])); el = d['elements']
pos = {x['id']: (round(x['lat'] * 1e7), round(x['lon'] * 1e7)) for x in el if x['type'] == 'node'}
adj = {}
for w in (x for x in el if x['type'] == 'way'):
    ns = w['nodes']
    for a, b in zip(ns, ns[1:]):
        if a != b and a in pos and b in pos:
            adj.setdefault(a, set()).add(b); adj.setdefault(b, set()).add(a)
seen = {}; best = []
for s in adj:
    if s in seen: continue
    comp = [s]; seen[s] = True; i = 0
    while i < len(comp):
        for t in adj[comp[i]]:
            if t not in seen: seen[t] = True; comp.append(t)
        i += 1
    if len(comp) > len(best): best = comp
ids = sorted(best); idx = {v: i for i, v in enumerate(ids)}
edges = sorted({(min(idx[a], idx[b]), max(idx[a], idx[b])) for a in ids for b in adj[a]})
with open(sys.argv[2], 'w') as f:
    f.write(f'{len(ids)} {len(edges)}\n')
    f.writelines(f'{pos[v][0]} {pos[v][1]}\n' for v in ids)
    f.writelines(f'{a} {b}\n' for a, b in edges)
print(len(ids), 'nodes', len(edges), 'edges')
