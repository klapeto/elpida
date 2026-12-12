#!/usr/bin/env python3
# Inputs above 512 KB for run-mem.sh, made on the test machine from s512 (inputs-size/<kind>/s512.<kind>): the 512 KB
# document's content repeated to the size (closest count). xml: the bills inside <bills> repeated; json: the entities
# repeated, every copy's top-level keys suffixed _r<copy> (no duplicate keys). Sizes in KB.
# Usage: make-big.py <inputs-size dir> <KB>...
import sys, re
d = sys.argv[1]
for kind in ('xml', 'json'):
    s = open(f"{d}/{kind}/s512.{kind}", 'rb').read()
    if kind == 'xml':
        head, tail = b'<?xml version="1.0"?>\n<bills>\n', b'\n</bills>\n'
        assert s.startswith(head) and s.endswith(tail)
        body = s[len(head):-len(tail)]; sep = b'\n'
        copy = lambda i: body
    else:
        head, tail = b'{"entities":{', b'}}'
        body = s[len(head):-len(tail)]; sep = b','
        # top-level entity keys are the only "Q<digits>":{"pageid" sequences
        copy = lambda i: re.sub(rb'"(Q\d+)":\{"pageid"', lambda m: b'"' + m.group(1) + b'_r%d":{"pageid"' % i, body)
    for kb in map(int, sys.argv[2:]):
        n = max(1, round(kb * 1024 / (len(body) + 1)))
        doc = head + sep.join(copy(i) for i in range(n)) + tail
        open(f"{d}/{kind}/s{kb}.{kind}", 'wb').write(doc)
        print(kind, kb, len(doc), n)
