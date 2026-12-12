# Wikidata items from Q2034821 on, 50 per wbgetentities request; keeps items whose compact JSON (as Special:EntityData
# serializes: {"entities":{"<id>":{...}}}, ASCII escapes) is 8.5-11 KB, until 1024.
import json, urllib.request, time, os
out = '/tmp/claude-1000/dl/json1024'; kept = len(os.listdir(out))
import urllib.error
q = max([int(f[1:-5]) for f in os.listdir(out)] + [2034820]) + 1	# resume after the last kept id
while kept < 1024:
    ids = '|'.join(f'Q{i}' for i in range(q, q + 50)); q += 50
    req = urllib.request.Request(f'https://www.wikidata.org/w/api.php?action=wbgetentities&ids={ids}&format=json',
                                 headers={'User-Agent': 'elpida-benchmark-inputs/1.0'})
    for attempt in range(8):
        try:
            d = json.load(urllib.request.urlopen(req, timeout=60)); break
        except urllib.error.HTTPError as e:
            if e.code != 429: raise
            time.sleep(int(e.headers.get('Retry-After') or 30) + 5)
    else:
        raise SystemExit('rate limited')
    for k, e in d.get('entities', {}).items():
        if 'missing' in e or e.get('type') != 'item': continue
        b = json.dumps({'entities': {k: e}}, separators=(',', ':'), ensure_ascii=True).encode()
        if 8500 <= len(b) <= 11000 and kept < 1024:
            open(f'{out}/{k}.json', 'wb').write(b); kept += 1
    time.sleep(3)
print('json-done', kept, 'last id', q - 1)
