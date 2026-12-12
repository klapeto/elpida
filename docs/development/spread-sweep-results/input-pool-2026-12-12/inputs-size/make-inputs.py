#!/usr/bin/env python3
# Size-sweep inputs: one document per size, each the first N real documents (in a fixed order) merged into one, N the
# one whose size is closest to the target; a larger input contains every smaller one. Order: the pool inputs 0-7
# (../inputs/<kind>/, 0 = the benchmark's embedded document), then the downloaded ones sorted by name.
#   xml:  <?xml version="1.0"?><bills> + each bill without its prologue (XML declaration, stylesheet PI, DOCTYPE)
#         + </bills>. Bills with <pagebreak/> are skipped (Elpida's XML parser rejects it, see README).
#   json: {"entities":{ + each file's entity, as fetched + }}
# Usage: make-inputs.py <pool inputs dir> <downloads dir with xml/ and json/> <out dir>
import sys, os, re
pool, dl, out = sys.argv[1:4]
SIZES = [8, 16, 32, 64, 128, 256, 512]
def docs(kind):
    names = [f"{pool}/{kind}/{i}.{kind}" for i in range(8)]
    seen = {open(n, 'rb').read() for n in names}
    for f in sorted(os.listdir(f"{dl}/{kind}")):
        b = open(f"{dl}/{kind}/{f}", 'rb').read()
        if b in seen: continue
        if kind == 'xml' and (b'<pagebreak/>' in b or not b.startswith(b'<?xml')): continue
        if kind == 'json' and not (b.startswith(b'{"entities":{"Q') and 6000 <= len(b) <= 14000 and b.count(b'"type":"item"') >= 1): continue
        seen.add(b); names.append(f"{dl}/{kind}/{f}")
    return names
used = {}
for kind in ('xml', 'json'):
    bodies, srcs = [], []
    for n in docs(kind):
        b = open(n, 'rb').read()
        if kind == 'xml':
            b = re.sub(rb'^\s*<\?xml[^>]*\?>\s*(<\?xml-stylesheet[^>]*\?>\s*)?(<!DOCTYPE[^>]*>\s*)?', b'', b)
        else:
            assert b.startswith(b'{"entities":{') and b.endswith(b'}}'), n
            b = b[len(b'{"entities":{'):-2]
        bodies.append(b); srcs.append(os.path.basename(n))
    head, sep, tail = (b'<?xml version="1.0"?>\n<bills>\n', b'\n', b'\n</bills>\n') if kind == 'xml' else (b'{"entities":{', b',', b'}}')
    for s in SIZES:
        assert len(head + sep.join(bodies) + tail) > s * 1024, (kind, s)
        n = min(range(1, len(bodies) + 1), key=lambda k: abs(len(head + sep.join(bodies[:k]) + tail) - s * 1024))
        doc = head + sep.join(bodies[:n]) + tail
        open(f"{out}/{kind}/s{s}.{kind}", 'wb').write(doc)
        print(kind, s, len(doc), n)
    open(f"{out}/{kind}/order.txt", 'w').write("\n".join(srcs) + "\n")
