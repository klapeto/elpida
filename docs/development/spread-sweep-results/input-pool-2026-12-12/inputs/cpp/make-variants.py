# 8 variants of the compilation benchmark source for the input-pool test: the same core and application code, changed
# by three switches of about the same compile cost each (an extra sphere intersection in RunGeometry, no matrix
# inverse line, top 16 words formatted "{}:{}" instead of top 10 "{}={}" in RunText); variant 0 = the original.
# (The first set, inputs/cpp-v1, dropped RunText in half the variants: those compile 3x faster, see README.)
# Usage: make-variants.py <source> <out dir>
import sys, itertools
s = open(sys.argv[1]).read()
k = s.index('namespace app::geometry')
core, app = s[:k], s[k:]
box = '\t\tif (auto t = intersect_box(r, box)) sink.add(*t);\n'
inv = '\tif (auto inv = inverse(view)) sink.add((*inv)[0][0] + (*inv)[1][3]);\n'
top = 'text::analyze(ebs::string_view(text, size), 10)'
fmt = 'ebs::format("{}={}", w.first, w.second)'
for x in (box, inv, top, fmt):
    assert app.count(x) == 1, x
for i, (more, noinv, text) in enumerate(itertools.product((0, 1), repeat=3)):
    a = app
    if more: a = a.replace(box, box + '\t\tif (auto t = intersect_sphere(r, vec3<double>(3, 2, 1), 2.5)) sink.add(*t);\n')
    if noinv: a = a.replace(inv, '')
    if text: a = a.replace(top, top[:-3] + '16)').replace(fmt, fmt.replace('{}={}', '{}:{}'))
    open(f'{sys.argv[2]}/{i}.cpp', 'w').write(core + a)
