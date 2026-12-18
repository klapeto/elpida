# Memory check only: sets the input of the reshape-fixed MobileNetV2 (fix-reshape.py output) to SIZE x SIZE, so onnx2c
# generates the same network for a smaller image (same 14 MB of weights; activations and compute scale with the area).
import sys
import onnx

m = onnx.load(sys.argv[1])
dims = m.graph.input[0].type.tensor_type.shape.dim
dims[2].dim_value = dims[3].dim_value = int(sys.argv[3])
onnx.checker.check_model(m)
onnx.save(m, sys.argv[2])
