// TEST-ONLY batch D: image classification with runtime-style plain-C kernels. The same MobileNetV2 1.0 as batch C
// (weights exported by inputs/export-weights.py), run the way portable inference runtimes run it without SIMD:
// XNNPACK's scalar microkernels as the model (f32-gemm 4x4 and 1x4, f32-igemm 4x4, f32-dwconv 9p1c acc2), NHWC
// activations, weights packed once at setup, indirection buffers for the 3x3 convolutions, activations in one arena
// planned by tensor lifetime (as XNNPACK's memory planner). The image size comes from the input file (224, or 160/112
// for the memory check).
#include "Workload.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <sstream>

namespace Elpida::Benchmarks::Candidates2
{
	namespace
	{
		constexpr int NR = 4;

		// f32-gemm-minmax MRx4 scalar: C[mr x nc] = A[mr x kc] * W + bias. W packed per 4 columns: 4 bias, kc x 4
		// weights. Rows past mr repeat the last row (as XNNPACK's pointer clamping).
		template <int MR>
		void Gemm(int mr, int nc, int kc, const float* a, std::size_t as, const float* w, float* c, std::size_t cs,
				float lo, float hi)
		{
			const float* ap[MR];
			float* cp[MR];
			for (int i = 0; i < MR; ++i)
			{
				const int r = i < mr ? i : mr - 1;
				ap[i] = a + r * as;
				cp[i] = c + r * cs;
			}
			do
			{
				float acc[MR][NR];
				for (int j = 0; j < NR; ++j)
					for (int i = 0; i < MR; ++i) acc[i][j] = w[j];
				w += NR;
				for (int k = 0; k < kc; ++k)
				{
					float va[MR];
					for (int i = 0; i < MR; ++i) va[i] = ap[i][k];
					const float vb0 = w[0], vb1 = w[1], vb2 = w[2], vb3 = w[3];
					w += NR;
					for (int i = 0; i < MR; ++i)
					{
						acc[i][0] += va[i] * vb0;
						acc[i][1] += va[i] * vb1;
						acc[i][2] += va[i] * vb2;
						acc[i][3] += va[i] * vb3;
					}
				}
				for (int i = 0; i < MR; ++i)
					for (int j = 0; j < NR; ++j) acc[i][j] = std::min(std::max(acc[i][j], lo), hi);
				const int n = nc < NR ? nc : NR;
				for (int i = MR - 1; i >= 0; --i)
				{
					for (int j = 0; j < n; ++j) cp[i][j] = acc[i][j];
					cp[i] += NR;
				}
				nc -= NR;
			} while (nc > 0);
		}

		// f32-igemm-minmax 4x4 scalar: as Gemm, A given per output pixel as ks pointers (indirection) of kc channels.
		// W packed per 4 columns: 4 bias, ks x kc x 4 weights.
		template <int MR>
		void IGemm(int mr, int nc, int kc, int ks, const float* const* ind, const float* w, float* c, std::size_t cs,
				float lo, float hi)
		{
			float* cp[MR];
			for (int i = 0; i < MR; ++i) cp[i] = c + (i < mr ? i : mr - 1) * cs;
			do
			{
				float acc[MR][NR];
				for (int j = 0; j < NR; ++j)
					for (int i = 0; i < MR; ++i) acc[i][j] = w[j];
				w += NR;
				for (int s = 0; s < ks; ++s)
				{
					const float* ap[MR];
					for (int i = 0; i < MR; ++i) ap[i] = ind[(i < mr ? i : mr - 1) * ks + s];
					for (int k = 0; k < kc; ++k)
					{
						const float vb0 = w[0], vb1 = w[1], vb2 = w[2], vb3 = w[3];
						w += NR;
						for (int i = 0; i < MR; ++i)
						{
							const float va = ap[i][k];
							acc[i][0] += va * vb0;
							acc[i][1] += va * vb1;
							acc[i][2] += va * vb2;
							acc[i][3] += va * vb3;
						}
					}
				}
				for (int i = 0; i < MR; ++i)
					for (int j = 0; j < NR; ++j) acc[i][j] = std::min(std::max(acc[i][j], lo), hi);
				const int n = nc < NR ? nc : NR;
				for (int i = MR - 1; i >= 0; --i)
				{
					for (int j = 0; j < n; ++j) cp[i][j] = acc[i][j];
					cp[i] += NR;
				}
				nc -= NR;
			} while (nc > 0);
		}

		// f32-dwconv-minmax 9p1c scalar acc2: one output pixel, 9 input pointers, W per channel: bias, 9 weights.
		void DwConv9(int channels, const float* const* in, const float* w, float* out, float lo, float hi)
		{
			const float *i0 = in[0], *i1 = in[1], *i2 = in[2], *i3 = in[3], *i4 = in[4], *i5 = in[5], *i6 = in[6],
					*i7 = in[7], *i8 = in[8];
			for (int c = 0; c < channels; ++c)
			{
				float acc0 = w[0] + i0[c] * w[1];
				float acc1 = i1[c] * w[2];
				acc0 += i2[c] * w[3];
				acc1 += i3[c] * w[4];
				acc0 += i4[c] * w[5];
				acc1 += i5[c] * w[6];
				acc0 += i6[c] * w[7];
				acc1 += i7[c] * w[8];
				acc0 += i8[c] * w[9];
				acc0 += acc1;
				w += 10;
				out[c] = std::min(std::max(acc0, lo), hi);
			}
		}

		struct Op
		{
			enum Kind { Conv1x1, ConvK, DwConv, Add, Gap, Fc } kind;
			int in, in2, out;
			int h, w, oh, ow, cin, cout, k, stride, pad;
			float lo, hi;
			std::vector<float> packed;
			std::vector<const float*> ind;
		};

		struct Shape
		{
			int h = 0, w = 0, c = 0;
			std::size_t Size() const { return std::size_t(h) * w * c; }
		};
	}

	struct ImageClassificationRt : Workload
	{
		std::vector<Op> ops;
		std::vector<float> arena, input, output, zero;
		std::vector<float*> ptr;
		std::vector<std::size_t> sizes;

		explicit ImageClassificationRt(const char* inputFile)
		{
			const auto raw = ReadInput(inputFile);
			const auto wraw = ReadInput("mobilenet-weights.f32");
			const auto opsRaw = ReadInput("mobilenet-ops.txt");
			std::vector<float> weights(wraw.size() / 4);
			std::memcpy(weights.data(), wraw.data(), weights.size() * 4);
			const int size = int(std::lround(std::sqrt(raw.size() / 12.0)));
			if (std::size_t(size) * size * 12 != raw.size()) throw ElpidaException("mobilenet input size");

			// Parse ops and infer shapes
			std::vector<Shape> shapes(1);
			shapes[0] = { size, size, 3 };
			std::istringstream text(std::string(opsRaw.begin(), opsRaw.end()));
			std::string line;
			auto shapeOf = [&](int t) -> Shape& {
				if (t >= int(shapes.size())) shapes.resize(t + 1);
				return shapes[t];
			};
			while (std::getline(text, line))
			{
				std::istringstream l(line);
				std::string kind;
				if (!(l >> kind)) continue;
				Op op{};
				op.lo = -INFINITY;
				op.hi = INFINITY;
				if (kind == "conv")
				{
					int group, relu6;
					std::size_t wo, bo;
					l >> op.in >> op.out >> op.k >> op.stride >> op.pad >> group >> op.cin >> op.cout >> relu6 >> wo >> bo;
					const Shape s = shapeOf(op.in);
					op.h = s.h;
					op.w = s.w;
					op.oh = (s.h + 2 * op.pad - op.k) / op.stride + 1;
					op.ow = (s.w + 2 * op.pad - op.k) / op.stride + 1;
					if (relu6)
					{
						op.lo = 0;
						op.hi = 6;
					}
					const float* w = &weights[wo];
					const float* b = &weights[bo];
					const int ks = op.k * op.k;
					if (group == op.cin && group == op.cout && op.k == 3)
					{
						op.kind = Op::DwConv;
						for (int c = 0; c < op.cout; ++c)
						{
							op.packed.push_back(b[c]);
							for (int t = 0; t < 9; ++t) op.packed.push_back(w[c * 9 + t]);
						}
					}
					else if (group == 1)
					{
						op.kind = op.k == 1 && op.stride == 1 && op.pad == 0 ? Op::Conv1x1 : Op::ConvK;
						for (int n0 = 0; n0 < op.cout; n0 += NR)
						{
							for (int j = 0; j < NR; ++j) op.packed.push_back(n0 + j < op.cout ? b[n0 + j] : 0.0f);
							for (int t = 0; t < ks; ++t)
								for (int c = 0; c < op.cin; ++c)
									for (int j = 0; j < NR; ++j)
										op.packed.push_back(n0 + j < op.cout ? w[(std::size_t(n0 + j) * op.cin + c) * ks + t] : 0.0f);
						}
					}
					else
						throw ElpidaException("unsupported grouped convolution");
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
					std::size_t wo, bo;
					l >> op.in >> op.out >> op.cin >> op.cout >> wo >> bo;
					const float* w = &weights[wo];
					const float* b = &weights[bo];
					for (int n0 = 0; n0 < op.cout; n0 += NR)
					{
						for (int j = 0; j < NR; ++j) op.packed.push_back(n0 + j < op.cout ? b[n0 + j] : 0.0f);
						for (int c = 0; c < op.cin; ++c)
							for (int j = 0; j < NR; ++j)
								op.packed.push_back(n0 + j < op.cout ? w[std::size_t(n0 + j) * op.cin + c] : 0.0f);
					}
					shapeOf(op.out) = { 1, 1, op.cout };
				}
				else
					throw ElpidaException("unknown op ", kind);
				ops.push_back(std::move(op));
			}

			// Memory plan: the input and the final output are external buffers; every other tensor gets an arena
			// offset (first fit, 64-byte aligned) for its lifetime, from the op that produces it to its last reader.
			const int tensors = int(shapes.size());
			const int last = ops.back().out;
			std::vector<int> lastUse(tensors, -1), offset(tensors, -1);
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
					const std::size_t need = (shapes[t].Size() + 15) / 16 * 16;
					std::sort(live.begin(), live.end(), [](const Block& a, const Block& b) { return a.at < b.at; });
					std::size_t at = 0;
					for (const auto& b : live)
					{
						if (b.at >= at + need) break;
						at = std::max(at, b.at + b.size);
					}
					live.push_back({ at, need, t });
					offset[t] = int(at);
					arenaSize = std::max(arenaSize, at + need);
				}
				live.erase(std::remove_if(live.begin(), live.end(), [&](const Block& b) {
					return lastUse[b.tensor] <= i && b.tensor != t;
				}), live.end());
			}
			arena.assign(arenaSize + 16, 0.0f);
			float* base = arena.data();
			while (reinterpret_cast<std::uintptr_t>(base) % 64) ++base;
			input.resize(shapes[0].Size());
			output.resize(shapes[last].Size());
			ptr.assign(tensors, nullptr);
			for (const auto& s : shapes) sizes.push_back(s.Size());
			for (int t = 0; t < tensors; ++t)
				if (offset[t] >= 0) ptr[t] = base + offset[t];
			ptr[0] = input.data();
			ptr[last] = output.data();
			arenaFloats = arenaSize;

			// Indirection buffers for the 3x3 convolutions (setup time, as XNNPACK)
			int maxC = 0;
			for (const auto& op : ops) maxC = std::max(maxC, op.cin);
			zero.assign(maxC, 0.0f);
			for (auto& op : ops)
			{
				if (op.kind != Op::DwConv && op.kind != Op::ConvK) continue;
				for (int oy = 0; oy < op.oh; ++oy)
					for (int ox = 0; ox < op.ow; ++ox)
						for (int ky = 0; ky < op.k; ++ky)
							for (int kx = 0; kx < op.k; ++kx)
							{
								const int iy = oy * op.stride - op.pad + ky, ix = ox * op.stride - op.pad + kx;
								op.ind.push_back(iy < 0 || ix < 0 || iy >= op.h || ix >= op.w
										? zero.data() : ptr[op.in] + (std::size_t(iy) * op.w + ix) * op.cin);
							}
			}

			// NCHW file to NHWC input
			std::vector<float> nchw(raw.size() / 4);
			std::memcpy(nchw.data(), raw.data(), raw.size());
			for (int c = 0; c < 3; ++c)
				for (int p = 0; p < size * size; ++p) input[std::size_t(p) * 3 + c] = nchw[std::size_t(c) * size * size + p];

			Run();
			for (float v : output)
				if (!std::isfinite(v)) throw ElpidaException("mobilenet output not finite");
			if (const char* dump = std::getenv("CAND_ML_DUMP"))
			{
				FILE* f = std::fopen(dump, "wb");
				std::fwrite(output.data(), 4, output.size(), f);
				std::fclose(f);
			}
			if (std::getenv("CAND_ML_ARENA")) std::fprintf(stderr, "arena %zu bytes\n", arenaFloats * 4);
		}

		std::size_t arenaFloats = 0;

		void Run()
		{
			for (auto& op : ops)
			{
				const float* in = ptr[op.in];
				float* out = ptr[op.out];
				switch (op.kind)
				{
				case Op::Conv1x1:
				{
					const int m = op.oh * op.ow;
					for (int r = 0; r < m; r += 4)
						Gemm<4>(std::min(4, m - r), op.cout, op.cin, in + std::size_t(r) * op.cin, op.cin, op.packed.data(),
								out + std::size_t(r) * op.cout, op.cout, op.lo, op.hi);
					break;
				}
				case Op::ConvK:
				{
					const int m = op.oh * op.ow, ks = op.k * op.k;
					for (int r = 0; r < m; r += 4)
						IGemm<4>(std::min(4, m - r), op.cout, op.cin, ks, op.ind.data() + std::size_t(r) * ks,
								op.packed.data(), out + std::size_t(r) * op.cout, op.cout, op.lo, op.hi);
					break;
				}
				case Op::DwConv:
				{
					const int m = op.oh * op.ow;
					for (int p = 0; p < m; ++p)
						DwConv9(op.cout, op.ind.data() + std::size_t(p) * 9, op.packed.data(), out + std::size_t(p) * op.cout,
								op.lo, op.hi);
					break;
				}
				case Op::Add:
				{
					const float* b = ptr[op.in2];
					const std::size_t n = sizes[op.out];
					for (std::size_t i = 0; i < n; ++i) out[i] = in[i] + b[i];
					break;
				}
				case Op::Gap:
				{
					const int m = op.h * op.w, c = op.cin;
					for (int j = 0; j < c; ++j) out[j] = 0.0f;
					for (int p = 0; p < m; ++p)
						for (int j = 0; j < c; ++j) out[j] += in[std::size_t(p) * c + j];
					const float scale = 1.0f / float(m);
					for (int j = 0; j < c; ++j) out[j] *= scale;
					break;
				}
				case Op::Fc:
					Gemm<1>(1, op.cout, op.cin, in, op.cin, op.packed.data(), out, op.cout, op.lo, op.hi);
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

	std::unique_ptr<Workload> MakeImageClassificationRt(const char* file)
	{
		return std::make_unique<ImageClassificationRt>(file);
	}
	std::unique_ptr<Workload> MakeImageClassificationRt224() { return MakeImageClassificationRt("mobilenet-input.f32"); }
	std::unique_ptr<Workload> MakeImageClassificationRt160() { return MakeImageClassificationRt("mobilenet-input-160.f32"); }
	std::unique_ptr<Workload> MakeImageClassificationRt112() { return MakeImageClassificationRt("mobilenet-input-112.f32"); }
}
