# Runtime-kernel image classification: writes the reshape-fixed MobileNetV2 (fix-reshape.py output) as an op list
# (mobilenet-ops.txt) and its weights as raw little-endian floats (mobilenet-weights.f32), as stored in the ONNX file
# (batch norm is already folded into the convolutions). Each Clip(0, 6) that follows a Conv is fused into it. Tensors
# are numbered in order of production; tensor 0 is the input. Op lines:
#   conv IN OUT KERNEL STRIDE PAD GROUP CIN COUT RELU6 WEIGHT_OFFSET BIAS_OFFSET   (weights OIHW, offsets in floats)
#   add A B OUT
#   gap IN OUT
#   gemm IN OUT K N WEIGHT_OFFSET BIAS_OFFSET                                       (weights N x K)
# Usage: export-weights.py MODEL.onnx OUT_DIR
import sys
import numpy as np
import onnx
from onnx import numpy_helper

m = onnx.load(sys.argv[1])
g = m.graph
init = {t.name: numpy_helper.to_array(t) for t in g.initializer}
consumers = {}
for n in g.node:
    for i in n.input:
        consumers.setdefault(i, []).append(n)
ids = {g.input[0].name: 0}
blob = []
size = 0


def put(a):
    global size
    a = np.ascontiguousarray(a, dtype='<f4').ravel()
    off = size
    blob.append(a)
    size += a.size
    return off


def tid(name):
    if name not in ids:
        ids[name] = len(ids)
    return ids[name]


lines = []
skip = set()
for n in g.node:
    if id(n) in skip or n.op_type == 'Reshape':
        if n.op_type == 'Reshape':
            ids[n.output[0]] = ids[n.input[0]]
        continue
    a = {x.name: onnx.helper.get_attribute_value(x) for x in n.attribute}
    if n.op_type == 'Conv':
        w, b = init[n.input[1]], init[n.input[2]]
        out = n.output[0]
        relu6 = 0
        c = consumers.get(out, [])
        if len(c) == 1 and c[0].op_type == 'Clip':
            lo, hi = (float(init[c[0].input[j]].item()) for j in (1, 2))
            assert (lo, hi) == (0.0, 6.0), (lo, hi)
            skip.add(id(c[0]))
            out = c[0].output[0]
            relu6 = 1
        k = a['kernel_shape']
        assert k[0] == k[1] and a['strides'][0] == a['strides'][1] and len(set(a['pads'])) == 1
        assert a.get('dilations', [1, 1]) == [1, 1]
        group = a.get('group', 1)
        cout, cin_g = w.shape[0], w.shape[1]
        lines.append(f"conv {tid(n.input[0])} {tid(out)} {k[0]} {a['strides'][0]} {a['pads'][0]} {group} "
                     f"{cin_g * group} {cout} {relu6} {put(w)} {put(b)}")
    elif n.op_type == 'Add':
        lines.append(f"add {tid(n.input[0])} {tid(n.input[1])} {tid(n.output[0])}")
    elif n.op_type == 'GlobalAveragePool':
        lines.append(f"gap {tid(n.input[0])} {tid(n.output[0])}")
    elif n.op_type == 'Gemm':
        assert a.get('transB') == 1 and a.get('alpha', 1.0) == 1.0 and a.get('beta', 1.0) == 1.0
        w, b = init[n.input[1]], init[n.input[2]]
        lines.append(f"gemm {tid(n.input[0])} {tid(n.output[0])} {w.shape[1]} {w.shape[0]} {put(w)} {put(b)}")
    else:
        raise SystemExit(f"unsupported op {n.op_type}")
open(f"{sys.argv[2]}/mobilenet-ops.txt", "w").write("\n".join(lines) + "\n")
np.concatenate(blob).astype('<f4').tofile(f"{sys.argv[2]}/mobilenet-weights.f32")
print(len(lines), "ops,", size, "floats")
