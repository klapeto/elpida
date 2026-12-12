#!/usr/bin/env python3
# Rebuilds the SQLite and QuickJS inputs of this record.
#   bills.tsv: from the govinfo bulk data JSON listings of BILLS/119/<session>/<type> (one file per session and type,
#              saved as list-<session>-<type>.json): name, type, number, version, session, size, last modified, sorted.
#   book.txt:  Project Gutenberg #1342 plain text between the START and END markers, one paragraph per line.
#   docs.md:   the five docs (at dc8f24e1) joined with NUL.
# Usage: make-inputs.py <listings dir> <pg1342.txt> <repository root> <out dir>
import sys, json, glob, re, os
lists, book, repo, out = sys.argv[1:5]
rows = []
for f in sorted(glob.glob(os.path.join(lists, 'list-*.json'))):
    for x in json.load(open(f))['files']:
        m = re.match(r'BILLS-(\d+)([a-z]+?)(\d+)([a-z]+)\.xml$', x['name'])
        if m:
            rows.append((x['name'], m.group(2), int(m.group(3)), m.group(4), int(x['link'].split('/')[-3]), x['size'],
                         x['formattedLastModifiedTime']))
rows.sort()
open(os.path.join(out, 'bills.tsv'), 'w').write(''.join('\t'.join(map(str, r)) + '\n' for r in rows))
t = open(book, encoding='utf-8').read()
a = t.index('\n', t.index('*** START OF')); b = t.index('*** END OF')
paras = [p for p in (re.sub(r'\s+', ' ', p).strip() for p in re.split(r'\n\s*\n', t[a:b])) if p]
open(os.path.join(out, 'book.txt'), 'w', encoding='utf-8').write('\n'.join(paras) + '\n')
docs = ['README', 'android', 'reference-run', 'scoring', 'code-parity']
open(os.path.join(out, 'docs.md'), 'w').write('\0'.join(open(os.path.join(repo, 'docs/development', d + '.md')).read() for d in docs))
print(len(rows), 'bills,', len(paras), 'paragraphs')
