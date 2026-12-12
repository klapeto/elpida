# FIRST SET (replaced, see README): 8 variants of the compilation benchmark source: the same core, the application part changed by three switches
# (without RunText, an extra sphere intersection in RunGeometry, without the matrix inverse line); variant 0 = the
# original. Usage: make-variants.py <source> <out dir>
import sys, itertools
s = open(sys.argv[1]).read()
k = s.index('namespace app::geometry')
core, app = s[:k], s[k:]
box = '\t\tif (auto t = intersect_box(r, box)) sink.add(*t);\n'
inv = '\tif (auto inv = inverse(view)) sink.add((*inv)[0][0] + (*inv)[1][3]);\n'
assert box in app and inv in app
for i, (notext, more, noinv) in enumerate(itertools.product((0, 1), repeat=3)):
    a = app
    if notext: a = a[:a.index('extern "C" uint64_t RunText')]
    if more: a = a.replace(box, box + '\t\tif (auto t = intersect_sphere(r, vec3<double>(3, 2, 1), 2.5)) sink.add(*t);\n')
    if noinv: a = a.replace(inv, '')
    open(f'{sys.argv[2]}/{i}.cpp', 'w').write(core + a)
