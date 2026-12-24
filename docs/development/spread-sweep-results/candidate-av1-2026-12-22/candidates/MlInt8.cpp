// TEST-ONLY candidate: image classification with int8 quantized inference. The MobileNetV2 1.0 224 of the round-2
// candidates (op list and float weights from candidates-2026-12-16/inputs/export-weights.py, the same photo), quantized
// after training the way TFLite / XNNPACK run quantized models on CPUs, with XNNPACK's scalar qs8 microkernels as the
// model:
// - weights int8, symmetric, one scale per output channel (qc8w); bias int32 (scale input x weight), with the input
//   zero point folded in at packing (bias - zp_in * sum of the channel's weights), as XNNPACK packs them;
// - activations int8, asymmetric, one scale and zero point per tensor, from the ranges of a float pass over the photo
//   (calibration at setup, not timed); the input conversion from float is part of each inference;
// - qs8-qc8w-gemm 4x4 (1x1 convolutions) and 1x4 (classifier), qs8-qc8w-igemm 4x4 (first 3x3 convolution),
//   qs8-qc8w-dwconv 9p1c (depthwise 3x3), all with int32 accumulators and fp32 "fmagic" requantization; qs8-vadd with
//   fixed-point multipliers; qs8 global average pooling with fp32 requantization; ReLU6 as the requantization clamp;
// - NHWC, weights packed once, indirection buffers with a padding row of the input zero point, one int8 arena planned
//   by tensor lifetime (first fit), as the float runtime-kernel version (BatchD of round 2).
// The first inference prints the float pass against the ONNX reference (if mobilenet-ref.f32 is there), the int8
// result against the float pass (top 5, largest difference of the dequantized logits) and a hash of the int8 output.
#include "Workload.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <sstream>

namespace Elpida::Benchmarks::Candidates4
{
	namespace
	{
		constexpr int NR = 4;
		constexpr float MagicBias = 12582912.0f;	// 1.5 * 2^23

		// fp32 "fmagic" requantization (XNNPACK's scalar fp32 path): scale, clamp in float, round by adding the magic
		// bias and reading the bits back.
		struct Requant
		{
			float lo, hi;	// qmin - zp, qmax - zp
			std::int32_t magicLessZp;	// 0x4B400000 - zp
		};

		inline std::int8_t Quantize(float v, const Requant& r)
		{
			v = std::max(v, r.lo);
			v = std::min(v, r.hi);
			v += MagicBias;
			std::int32_t bits;
			std::memcpy(&bits, &v, 4);
			return std::int8_t(bits - r.magicLessZp);
		}

		// qs8-qc8w-gemm-minmax-fp32 MRx4 scalar fmagic: C[mr x nc] = A[mr x kc] * W. Per block of 4 columns: bias
		// (int32, zero point folded), kc x 4 int8 weights, 4 float scales. Rows past mr repeat the last row.
		template <int MR>
		void Gemm(int mr, int nc, int kc, const std::int8_t* a, std::size_t as, const std::int32_t* bias,
				const std::int8_t* w, const float* scale, std::int8_t* c, std::size_t cs, const Requant& rq)
		{
			const std::int8_t* ap[MR];
			std::int8_t* cp[MR];
			for (int i = 0; i < MR; ++i)
			{
				const int r = i < mr ? i : mr - 1;
				ap[i] = a + r * as;
				cp[i] = c + r * cs;
			}
			do
			{
				std::int32_t acc[MR][NR];
				for (int j = 0; j < NR; ++j)
					for (int i = 0; i < MR; ++i) acc[i][j] = bias[j];
				bias += NR;
				for (int k = 0; k < kc; ++k)
				{
					std::int32_t va[MR];
					for (int i = 0; i < MR; ++i) va[i] = ap[i][k];
					const std::int32_t vb0 = w[0], vb1 = w[1], vb2 = w[2], vb3 = w[3];
					w += NR;
					for (int i = 0; i < MR; ++i)
					{
						acc[i][0] += va[i] * vb0;
						acc[i][1] += va[i] * vb1;
						acc[i][2] += va[i] * vb2;
						acc[i][3] += va[i] * vb3;
					}
				}
				const int n = nc < NR ? nc : NR;
				for (int i = MR - 1; i >= 0; --i)
				{
					for (int j = 0; j < n; ++j) cp[i][j] = Quantize(float(acc[i][j]) * scale[j], rq);
					cp[i] += NR;
				}
				scale += NR;
				nc -= NR;
			} while (nc > 0);
		}

		// qs8-qc8w-igemm-minmax-fp32 4x4 scalar fmagic: as Gemm, A given per output pixel as ks pointers.
		template <int MR>
		void IGemm(int mr, int nc, int kc, int ks, const std::int8_t* const* ind, const std::int32_t* bias,
				const std::int8_t* w, const float* scale, std::int8_t* c, std::size_t cs, const Requant& rq)
		{
			std::int8_t* cp[MR];
			for (int i = 0; i < MR; ++i) cp[i] = c + (i < mr ? i : mr - 1) * cs;
			do
			{
				std::int32_t acc[MR][NR];
				for (int j = 0; j < NR; ++j)
					for (int i = 0; i < MR; ++i) acc[i][j] = bias[j];
				bias += NR;
				for (int s = 0; s < ks; ++s)
				{
					const std::int8_t* ap[MR];
					for (int i = 0; i < MR; ++i) ap[i] = ind[(i < mr ? i : mr - 1) * ks + s];
					for (int k = 0; k < kc; ++k)
					{
						const std::int32_t vb0 = w[0], vb1 = w[1], vb2 = w[2], vb3 = w[3];
						w += NR;
						for (int i = 0; i < MR; ++i)
						{
							const std::int32_t va = ap[i][k];
							acc[i][0] += va * vb0;
							acc[i][1] += va * vb1;
							acc[i][2] += va * vb2;
							acc[i][3] += va * vb3;
						}
					}
				}
				const int n = nc < NR ? nc : NR;
				for (int i = MR - 1; i >= 0; --i)
				{
					for (int j = 0; j < n; ++j) cp[i][j] = Quantize(float(acc[i][j]) * scale[j], rq);
					cp[i] += NR;
				}
				scale += NR;
				nc -= NR;
			} while (nc > 0);
		}

		// qs8-qc8w-dwconv-minmax-fp32 9p1c scalar fmagic: one output pixel, 9 input pointers; per channel: bias, 9
		// weights; scales separately.
		void DwConv9(int channels, const std::int8_t* const* in, const std::int32_t* bias, const std::int8_t* w,
				const float* scale, std::int8_t* out, const Requant& rq)
		{
			const std::int8_t *i0 = in[0], *i1 = in[1], *i2 = in[2], *i3 = in[3], *i4 = in[4], *i5 = in[5], *i6 = in[6],
					*i7 = in[7], *i8 = in[8];
			for (int c = 0; c < channels; ++c)
			{
				std::int32_t acc = bias[c];
				acc += std::int32_t(i0[c]) * w[0];
				acc += std::int32_t(i1[c]) * w[1];
				acc += std::int32_t(i2[c]) * w[2];
				acc += std::int32_t(i3[c]) * w[3];
				acc += std::int32_t(i4[c]) * w[4];
				acc += std::int32_t(i5[c]) * w[5];
				acc += std::int32_t(i6[c]) * w[6];
				acc += std::int32_t(i7[c]) * w[7];
				acc += std::int32_t(i8[c]) * w[8];
				w += 9;
				out[c] = Quantize(float(acc) * scale[c], rq);
			}
		}

		struct QParams
		{
			float scale = 1.0f;
			std::int32_t zp = 0;
		};

		struct Op
		{
			enum Kind { Conv1x1, ConvK, DwConv, Add, Gap, Fc } kind;
			int in, in2, out;
			int h, w, oh, ow, cin, cout, k, stride, pad, group;
			bool relu6;
			std::size_t wo, bo;
			// int8
			std::vector<std::int8_t> packed;
			std::vector<std::int32_t> bias;
			std::vector<float> scale;
			std::vector<const std::int8_t*> ind;
			std::vector<std::int8_t> padding;
			Requant rq;
			std::int32_t addBias = 0, addMulA = 0, addMulB = 0, addShift = 0, qmin = -128, qmax = 127, zpOut = 0;
			float gapScale = 0;
			std::int32_t gapBias = 0;
		};

		struct Shape
		{
			int h = 0, w = 0, c = 0;
			std::size_t Size() const { return std::size_t(h) * w * c; }
		};

		Requant MakeRequant(const QParams& out, float lo, float hi)
		{
			int qmin = -128, qmax = 127;
			if (std::isfinite(lo)) qmin = std::max(qmin, int(std::lround(lo / out.scale)) + out.zp);
			if (std::isfinite(hi)) qmax = std::min(qmax, int(std::lround(hi / out.scale)) + out.zp);
			return { float(qmin - out.zp), float(qmax - out.zp), std::int32_t(0x4B400000) - out.zp };
		}
	}

	struct ImageClassificationInt8 : Workload
	{
		std::vector<Op> ops;
		std::vector<Shape> shapes;
		std::vector<QParams> q;
		std::vector<std::int8_t> arena, qinput, output;
		std::vector<float> input;	// NHWC float, converted each inference
		std::vector<std::int8_t*> ptr;
		Requant inputRq;
		float inputInvScale = 1;

		ImageClassificationInt8()
		{
			const auto raw = ReadInput("mobilenet-input.f32");
			const auto wraw = ReadInput("mobilenet-weights.f32");
			const auto opsRaw = ReadInput("mobilenet-ops.txt");
			std::vector<float> weights(wraw.size() / 4);
			std::memcpy(weights.data(), wraw.data(), weights.size() * 4);
			const int size = int(std::lround(std::sqrt(raw.size() / 12.0)));
			if (std::size_t(size) * size * 12 != raw.size()) throw ElpidaException("mobilenet input size");

			shapes.resize(1);
			shapes[0] = { size, size, 3 };
			auto shapeOf = [&](int t) -> Shape& {
				if (t >= int(shapes.size())) shapes.resize(t + 1);
				return shapes[t];
			};
			std::istringstream text(std::string(opsRaw.begin(), opsRaw.end()));
			std::string line;
			while (std::getline(text, line))
			{
				std::istringstream l(line);
				std::string kind;
				if (!(l >> kind)) continue;
				Op op{};
				if (kind == "conv")
				{
					int relu6;
					l >> op.in >> op.out >> op.k >> op.stride >> op.pad >> op.group >> op.cin >> op.cout >> relu6 >> op.wo >> op.bo;
					op.relu6 = relu6 != 0;
					const Shape s = shapeOf(op.in);
					op.h = s.h;
					op.w = s.w;
					op.oh = (s.h + 2 * op.pad - op.k) / op.stride + 1;
					op.ow = (s.w + 2 * op.pad - op.k) / op.stride + 1;
					if (op.group == op.cin && op.group == op.cout && op.k == 3) op.kind = Op::DwConv;
					else if (op.group == 1) op.kind = op.k == 1 && op.stride == 1 && op.pad == 0 ? Op::Conv1x1 : Op::ConvK;
					else throw ElpidaException("unsupported grouped convolution");
					shapeOf(op.out) = { op.oh, op.ow, op.cout };
				}
				else if (kind == "add")
				{
					op.kind = Op::Add;
					l >> op.in >> op.in2 >> op.out;
					shapeOf(op.out) = shapeOf(op.in);
				}
				else if (kind == "gap")
				{
					op.kind = Op::Gap;
					l >> op.in >> op.out;
					const Shape s = shapeOf(op.in);
					op.h = s.h;
					op.w = s.w;
					op.cin = op.cout = s.c;
					shapeOf(op.out) = { 1, 1, s.c };
				}
				else if (kind == "gemm")
				{
					op.kind = Op::Fc;
					l >> op.in >> op.out >> op.cin >> op.cout >> op.wo >> op.bo;
					shapeOf(op.out) = { 1, 1, op.cout };
				}
				else
					throw ElpidaException("unknown op ", kind);
				ops.push_back(std::move(op));
			}
			const int tensors = int(shapes.size());
			const int last = ops.back().out;

			// NCHW file to NHWC float input
			std::vector<float> nchw(raw.size() / 4);
			std::memcpy(nchw.data(), raw.data(), raw.size());
			input.resize(shapes[0].Size());
			for (int c = 0; c < 3; ++c)
				for (int p = 0; p < size * size; ++p) input[std::size_t(p) * 3 + c] = nchw[std::size_t(c) * size * size + p];

			// Calibration: a plain float pass keeping every tensor, for the ranges (and the accuracy check)
			std::vector<std::vector<float>> f(tensors);
			f[0] = input;
			for (const auto& op: ops)
			{
				const auto& in = f[op.in];
				auto& out = f[op.out];
				out.assign(shapes[op.out].Size(), 0.0f);
				switch (op.kind)
				{
				case Op::Conv1x1:
				case Op::ConvK:
				case Op::DwConv:
				{
					const float* w = &weights[op.wo];
					const float* b = &weights[op.bo];
					const int ks = op.k * op.k;
					const bool dw = op.kind == Op::DwConv;
					for (int oy = 0; oy < op.oh; ++oy)
						for (int ox = 0; ox < op.ow; ++ox)
							for (int co = 0; co < op.cout; ++co)
							{
								double acc = b[co];
								for (int ky = 0; ky < op.k; ++ky)
									for (int kx = 0; kx < op.k; ++kx)
									{
										const int iy = oy * op.stride - op.pad + ky, ix = ox * op.stride - op.pad + kx;
										if (iy < 0 || ix < 0 || iy >= op.h || ix >= op.w) continue;
										const float* px = &in[(std::size_t(iy) * op.w + ix) * op.cin];
										const int t = ky * op.k + kx;
										if (dw) acc += double(px[co]) * w[co * 9 + t];
										else
											for (int ci = 0; ci < op.cin; ++ci)
												acc += double(px[ci]) * w[(std::size_t(co) * op.cin + ci) * ks + t];
									}
								float v = float(acc);
								if (op.relu6) v = std::min(std::max(v, 0.0f), 6.0f);
								out[(std::size_t(oy) * op.ow + ox) * op.cout + co] = v;
							}
					break;
				}
				case Op::Add:
					for (std::size_t i = 0; i < out.size(); ++i) out[i] = in[i] + f[op.in2][i];
					break;
				case Op::Gap:
				{
					const int m = op.h * op.w;
					for (int c = 0; c < op.cin; ++c)
					{
						double s = 0;
						for (int p = 0; p < m; ++p) s += in[std::size_t(p) * op.cin + c];
						out[c] = float(s / m);
					}
					break;
				}
				case Op::Fc:
				{
					const float* w = &weights[op.wo];
					const float* b = &weights[op.bo];
					for (int co = 0; co < op.cout; ++co)
					{
						double acc = b[co];
						for (int ci = 0; ci < op.cin; ++ci) acc += double(in[ci]) * w[std::size_t(co) * op.cin + ci];
						out[co] = float(acc);
					}
					break;
				}
				}
			}
			q.resize(tensors);
			for (int t = 0; t < tensors; ++t)
			{
				float mn = 0, mx = 0;
				for (float v: f[t])
				{
					mn = std::min(mn, v);
					mx = std::max(mx, v);
				}
				q[t].scale = mx > mn ? (mx - mn) / 255.0f : 1.0f;
				q[t].zp = std::clamp(int(std::lround(-128.0 - mn / q[t].scale)), -128, 127);
			}

			// Quantize and pack
			for (auto& op: ops)
			{
				const QParams qi = q[op.in], qo = q[op.out];
				op.zpOut = qo.zp;
				op.rq = MakeRequant(qo, op.relu6 ? 0.0f : -INFINITY, op.relu6 ? 6.0f : INFINITY);
				if (op.kind == Op::Add)
				{
					const QParams qb = q[op.in2];
					const double ra = qi.scale / qo.scale, rb = qb.scale / qo.scale;
					const int e = int(std::floor(std::log2(std::max(ra, rb))));
					op.addShift = 19 - e;
					if (op.addShift < 1 || op.addShift > 31) throw ElpidaException("add shift");
					op.addMulA = std::int32_t(std::lround(ra * std::ldexp(1.0, op.addShift)));
					op.addMulB = std::int32_t(std::lround(rb * std::ldexp(1.0, op.addShift)));
					op.addBias = -(qi.zp * op.addMulA + qb.zp * op.addMulB) + (1 << (op.addShift - 1));
					continue;
				}
				if (op.kind == Op::Gap)
				{
					const int m = op.h * op.w;
					op.gapScale = qi.scale / (qo.scale * m);
					op.gapBias = -qi.zp * m;
					continue;
				}
				const float* w = &weights[op.wo];
				const float* b = &weights[op.bo];
				const int ks = op.kind == Op::Fc ? 1 : op.k * op.k;
				const int perChannel = op.kind == Op::DwConv ? 9 : op.cin * ks;
				// per output channel: weight scale, int8 weights, folded bias, requantization scale
				std::vector<std::vector<std::int8_t>> wq(op.cout);
				std::vector<std::int32_t> bq(op.cout);
				std::vector<float> rs(op.cout);
				for (int co = 0; co < op.cout; ++co)
				{
					float maxAbs = 0;
					for (int i = 0; i < perChannel; ++i) maxAbs = std::max(maxAbs, std::fabs(w[std::size_t(co) * perChannel + i]));
					const float sw = maxAbs > 0 ? maxAbs / 127.0f : 1.0f;
					wq[co].resize(perChannel);
					std::int64_t sum = 0;
					for (int i = 0; i < perChannel; ++i)
					{
						wq[co][i] = std::int8_t(std::clamp(int(std::lround(w[std::size_t(co) * perChannel + i] / sw)), -127, 127));
						sum += wq[co][i];
					}
					bq[co] = std::int32_t(std::lround(double(b[co]) / (double(qi.scale) * sw)) - std::int64_t(qi.zp) * sum);
					rs[co] = qi.scale * sw / qo.scale;
				}
				if (op.kind == Op::DwConv)
				{
					for (int co = 0; co < op.cout; ++co)
					{
						op.bias.push_back(bq[co]);
						op.scale.push_back(rs[co]);
						for (int t = 0; t < 9; ++t) op.packed.push_back(wq[co][t]);
					}
				}
				else
				{
					// GEMM order: per block of 4 columns, k = (tap, cin), 4 weights each; OIHW gives index ci * ks + t
					for (int n0 = 0; n0 < op.cout; n0 += NR)
					{
						for (int j = 0; j < NR; ++j)
						{
							op.bias.push_back(n0 + j < op.cout ? bq[n0 + j] : 0);
							op.scale.push_back(n0 + j < op.cout ? rs[n0 + j] : 0.0f);
						}
						for (int t = 0; t < ks; ++t)
							for (int ci = 0; ci < op.cin; ++ci)
								for (int j = 0; j < NR; ++j)
									op.packed.push_back(n0 + j < op.cout ? wq[n0 + j][std::size_t(ci) * ks + t] : 0);
					}
				}
			}

			// Memory plan, as the float version (bytes)
			std::vector<int> lastUse(tensors, -1);
			std::vector<std::size_t> offset(tensors, SIZE_MAX);
			for (int i = 0; i < int(ops.size()); ++i)
			{
				lastUse[ops[i].in] = i;
				if (ops[i].kind == Op::Add) lastUse[ops[i].in2] = i;
			}
			struct Block { std::size_t at, size; int tensor; };
			std::vector<Block> live;
			std::size_t arenaSize = 0;
			for (int i = 0; i < int(ops.size()); ++i)
			{
				const int t = ops[i].out;
				if (t != last)
				{
					const std::size_t need = (shapes[t].Size() + 63) / 64 * 64;
					std::sort(live.begin(), live.end(), [](const Block& a, const Block& b) { return a.at < b.at; });
					std::size_t at = 0;
					for (const auto& bl: live)
					{
						if (bl.at >= at + need) break;
						at = std::max(at, bl.at + bl.size);
					}
					live.push_back({ at, need, t });
					offset[t] = at;
					arenaSize = std::max(arenaSize, at + need);
				}
				live.erase(std::remove_if(live.begin(), live.end(), [&](const Block& bl) {
					return lastUse[bl.tensor] <= i && bl.tensor != t;
				}), live.end());
			}
			arena.assign(arenaSize + 64, 0);
			std::int8_t* base = arena.data();
			while (reinterpret_cast<std::uintptr_t>(base) % 64) ++base;
			qinput.resize(shapes[0].Size());
			output.resize(shapes[last].Size());
			ptr.assign(tensors, nullptr);
			for (int t = 0; t < tensors; ++t)
				if (offset[t] != SIZE_MAX) ptr[t] = base + offset[t];
			ptr[0] = qinput.data();
			ptr[last] = output.data();

			for (auto& op: ops)
			{
				if (op.kind != Op::DwConv && op.kind != Op::ConvK) continue;
				op.padding.assign(op.cin, std::int8_t(q[op.in].zp));
				for (int oy = 0; oy < op.oh; ++oy)
					for (int ox = 0; ox < op.ow; ++ox)
						for (int ky = 0; ky < op.k; ++ky)
							for (int kx = 0; kx < op.k; ++kx)
							{
								const int iy = oy * op.stride - op.pad + ky, ix = ox * op.stride - op.pad + kx;
								op.ind.push_back(iy < 0 || ix < 0 || iy >= op.h || ix >= op.w
										? op.padding.data() : ptr[op.in] + (std::size_t(iy) * op.w + ix) * op.cin);
							}
			}
			inputRq = MakeRequant(q[0], -INFINITY, INFINITY);
			inputInvScale = 1.0f / q[0].scale;

			if (std::getenv("CAND_ML_DEBUG"))
			{
				for (std::size_t i = 0; i < input.size(); ++i) qinput[i] = Quantize(input[i] * inputInvScale, inputRq);
				for (std::size_t i = 0; i < ops.size(); ++i)
				{
					RunOp(ops[i]);
					const int t = ops[i].out;
					float d = 0, r = 0;
					for (std::size_t k = 0; k < f[t].size(); ++k)
					{
						d = std::max(d, std::fabs((ptr[t][k] - q[t].zp) * q[t].scale - f[t][k]));
						r = std::max(r, std::fabs(f[t][k]));
					}
					std::fprintf(stderr, "op %zu kind %d out %d scale %g zp %d: max diff %g of %g\n", i, int(ops[i].kind), t,
							q[t].scale, q[t].zp, d, r);
				}
			}
			Run();

			// Checks
			const auto& fl = f[last];
			std::string refNote = "no reference";
			const std::string refPath = InputPath("mobilenet-ref.f32");
			if (FILE* rf = std::fopen(refPath.c_str(), "rb"))
			{
				std::vector<float> ref(fl.size());
				const std::size_t n = std::fread(ref.data(), 4, ref.size(), rf);
				std::fclose(rf);
				float d = 0;
				for (std::size_t i = 0; i < n; ++i) d = std::max(d, std::fabs(ref[i] - fl[i]));
				refNote = "float vs ONNX max diff " + std::to_string(d);
			}
			auto top5 = [](const std::vector<float>& v) {
				std::vector<int> idx(v.size());
				for (std::size_t i = 0; i < v.size(); ++i) idx[i] = int(i);
				std::partial_sort(idx.begin(), idx.begin() + 5, idx.end(), [&](int a, int b) { return v[a] > v[b]; });
				idx.resize(5);
				return idx;
			};
			std::vector<float> deq(output.size());
			const QParams qo = q[last];
			for (std::size_t i = 0; i < output.size(); ++i) deq[i] = (output[i] - qo.zp) * qo.scale;
			float d = 0, range = 0;
			for (std::size_t i = 0; i < deq.size(); ++i)
			{
				d = std::max(d, std::fabs(deq[i] - fl[i]));
				range = std::max(range, std::fabs(fl[i]));
			}
			const auto tf = top5(fl), tq = top5(deq);
			std::uint64_t hash = 0xcbf29ce484222325ULL;
			for (auto v: output) hash = (hash ^ std::uint8_t(v)) * 0x100000001b3ULL;
			std::fprintf(stderr, "int8 mobilenet: %s; top5 float %d %d %d %d %d int8 %d %d %d %d %d; int8 vs float "
								 "max diff %.4f (logits up to %.3f); arena %zu bytes; hash %016llx\n", refNote.c_str(),
					tf[0], tf[1], tf[2], tf[3], tf[4], tq[0], tq[1], tq[2], tq[3], tq[4], d, range, arenaSize,
					(unsigned long long)hash);
		}

		void Run()
		{
			// f32 -> qs8 conversion of the input (f32-qs8-vcvt scalar fmagic)
			for (std::size_t i = 0; i < input.size(); ++i) qinput[i] = Quantize(input[i] * inputInvScale, inputRq);
			for (auto& op: ops) RunOp(op);
		}

		void RunOp(Op& op)
		{
			{
				const std::int8_t* in = ptr[op.in];
				std::int8_t* out = ptr[op.out];
				switch (op.kind)
				{
				case Op::Conv1x1:
				{
					const int m = op.oh * op.ow;
					for (int r = 0; r < m; r += 4)
						Gemm<4>(std::min(4, m - r), op.cout, op.cin, in + std::size_t(r) * op.cin, op.cin, op.bias.data(),
								op.packed.data(), op.scale.data(), out + std::size_t(r) * op.cout, op.cout, op.rq);
					break;
				}
				case Op::ConvK:
				{
					const int m = op.oh * op.ow, ks = op.k * op.k;
					for (int r = 0; r < m; r += 4)
						IGemm<4>(std::min(4, m - r), op.cout, op.cin, ks, op.ind.data() + std::size_t(r) * ks,
								op.bias.data(), op.packed.data(), op.scale.data(), out + std::size_t(r) * op.cout, op.cout,
								op.rq);
					break;
				}
				case Op::DwConv:
				{
					const int m = op.oh * op.ow;
					for (int p = 0; p < m; ++p)
						DwConv9(op.cout, op.ind.data() + std::size_t(p) * 9, op.bias.data(), op.packed.data(),
								op.scale.data(), out + std::size_t(p) * op.cout, op.rq);
					break;
				}
				case Op::Add:
				{
					// qs8-vadd-minmax scalar: fixed-point multipliers, rounding folded into the bias
					const std::int8_t* b = ptr[op.in2];
					const std::size_t n = shapes[op.out].Size();
					for (std::size_t i = 0; i < n; ++i)
					{
						const std::int32_t acc = op.addBias + std::int32_t(in[i]) * op.addMulA + std::int32_t(b[i]) * op.addMulB;
						std::int32_t v = (acc >> op.addShift) + op.zpOut;
						v = std::max(v, op.qmin);
						v = std::min(v, op.qmax);
						out[i] = std::int8_t(v);
					}
					break;
				}
				case Op::Gap:
				{
					const int m = op.h * op.w, c = op.cin;
					std::int32_t acc[1280];
					if (c > 1280) throw ElpidaException("gap channels");
					for (int j = 0; j < c; ++j) acc[j] = op.gapBias;
					for (int p = 0; p < m; ++p)
						for (int j = 0; j < c; ++j) acc[j] += in[std::size_t(p) * c + j];
					for (int j = 0; j < c; ++j) out[j] = Quantize(float(acc[j]) * op.gapScale, op.rq);
					break;
				}
				case Op::Fc:
					Gemm<1>(1, op.cout, op.cin, in, op.cin, op.bias.data(), op.packed.data(), op.scale.data(), out,
							op.cout, op.rq);
					break;
				}
			}
		}

		void Iterate() override
		{
			Run();
			DoNotOptimize(output[0]);
		}
		std::size_t Amount() const override { return 1; }
	};

	std::unique_ptr<Workload> MakeImageClassificationInt8() { return std::make_unique<ImageClassificationInt8>(); }
}
