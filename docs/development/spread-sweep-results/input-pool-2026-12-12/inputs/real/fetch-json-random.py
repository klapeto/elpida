# 72 random Wikidata items (seeded ids from Q1-Q135000000, 50 per wbgetentities request, missing ids skipped), kept if
# the compact Special:EntityData form ({"entities":{"<id>":{...}}}, ASCII escapes) is at most 64 KB. Natural sizes.
import json, urllib.request, urllib.error, time, random, os, sys
out = sys.argv[1]; rng = random.Random(20261212); kept = 0; seen = 0; big = 0
while kept < 72:
    ids = '|'.join(f'Q{rng.randint(1, 135000000)}' for _ in range(50))
    req = urllib.request.Request(f'https://www.wikidata.org/w/api.php?action=wbgetentities&ids={ids}&format=json',
                                 headers={'User-Agent': 'elpida-benchmark-inputs/1.0'})
    for attempt in range(8):
        try: d = json.load(urllib.request.urlopen(req, timeout=60)); break
        except urllib.error.HTTPError as e:
            if e.code != 429: raise
            time.sleep(int(e.headers.get('Retry-After') or 30) + 5)
    for k, e in d.get('entities', {}).items():
        if 'missing' in e or e.get('type') != 'item': continue
        seen += 1
        b = json.dumps({'entities': {k: e}}, separators=(',', ':'), ensure_ascii=True).encode()
        if len(b) > 65536: big += 1; continue
        if kept < 72: open(f'{out}/{k}.json', 'wb').write(b); kept += 1
    time.sleep(3)
print('kept', kept, 'of', seen, 'existing items;', big, 'over 64 KB')
