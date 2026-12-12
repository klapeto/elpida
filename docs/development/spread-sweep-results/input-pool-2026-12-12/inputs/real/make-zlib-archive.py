#!/usr/bin/env python3
# The zlib decompression input of the real-content test: a ustar archive (mtime 0, mode 644, owner "elpida") of
# pg1342.txt (Pride and Prejudice, Project Gutenberg #1342, 772386 bytes), the first 16 sampled bills (xml-urls.txt)
# as bills/<name> and the first 16 sampled Wikidata items (json-candidates.txt order) as wikidata/<id>.json, compressed
# with zlib level 6 (zlib format, as ZlibDecompressionTask inflates). 1249280 bytes -> 364915.
# Usage: make-zlib-archive.py <pg1342.txt> <bills dir> <items dir> <xml-urls.txt> <out.zz>
import sys, os, io, tarfile, zlib
book, bills, items, urls, out = sys.argv[1:6]
pick = [l.strip().rsplit('/', 1)[1] for l in open(urls) if l.strip()]
js = sorted(os.listdir(items), key=lambda f: int(f[1:-5]))
buf = io.BytesIO()
with tarfile.open(fileobj=buf, mode='w', format=tarfile.USTAR_FORMAT) as t:
    for name, path in [('pg1342.txt', book)] + [(f'bills/{f}', f'{bills}/{f}') for f in pick[:16]] + \
                      [(f'wikidata/{f}', f'{items}/{f}') for f in js[:16]]:
        data = open(path, 'rb').read(); ti = tarfile.TarInfo(name); ti.size = len(data); ti.mtime = 0; ti.mode = 0o644
        ti.uname = ti.gname = 'elpida'; t.addfile(ti, io.BytesIO(data))
raw = buf.getvalue(); open(out, 'wb').write(zlib.compress(raw, 6)); print(len(raw), os.path.getsize(out))
