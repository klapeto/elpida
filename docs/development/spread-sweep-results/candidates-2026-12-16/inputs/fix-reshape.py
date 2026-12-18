# Replaces the run-time shape of MobileNetV2-12's final Reshape (Shape/Gather/Unsqueeze/Concat from the PyTorch
# export) by the constant [1, -1] (batch 1) and drops the nodes that only fed it, so onnx2c can compile the model.
import sys
import onnx
from onnx import helper, numpy_helper
import numpy as np

m = onnx.load(sys.argv[1])
g = m.graph
reshapes = [n for n in g.node if n.op_type == "Reshape"]
assert len(reshapes) == 1, [n.name for n in reshapes]
r = reshapes[0]
g.initializer.append(numpy_helper.from_array(np.array([1, -1], dtype=np.int64), name="elpida_flatten_shape"))
r.input[1] = "elpida_flatten_shape"
# Drop nodes whose outputs are no longer used (repeat until stable)
while True:
    used = {i for n in g.node for i in n.input} | {o.name for o in g.output}
    dead = [n for n in g.node if not any(o in used for o in n.output)]
    if not dead:
        break
    for n in dead:
        g.node.remove(n)
inp = g.input[0]
inp.type.tensor_type.shape.dim[0].dim_value = 1
onnx.checker.check_model(m)
onnx.save(m, sys.argv[2])
print("ops:", sorted({n.op_type for n in g.node}), "nodes:", len(g.node))
