// TEST-ONLY batch 3 candidates: spectrogram (Elpida's FFT) and FLAC decode of a real recording, JPEG decode and photo
// filters of a real photo, Box2D physics, route finding on a real road network.
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Optimization.hpp"
#include "Elpida/Core/Float.hpp"
#include "../Math/FFTCalculator.hpp"

#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#include "single/dr_flac.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "single/stb_image.h"
#include "box2d/box2d.h"

#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace Elpida::Benchmarks::Candidates
{
	struct Workload
	{
		virtual ~Workload() = default;
		virtual void Iterate() = 0;
		virtual std::size_t Bytes() const = 0;
	};

	static std::vector<unsigned char> ReadBytes(const char* name)
	{
		const char* dir = std::getenv("ELPIDA_CAND_DIR");
		std::string path = std::string(dir ? dir : ".") + "/" + name;
		FILE* f = std::fopen(path.c_str(), "rb");
		if (!f) throw ElpidaException("cannot open ", path);
		std::vector<unsigned char> data;
		unsigned char buf[65536];
		std::size_t n;
		while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.insert(data.end(), buf, buf + n);
		std::fclose(f);
		return data;
	}

	// Spectrogram of 10 s of a real recording (mono, 44.1 kHz, 16 bit): 2048-point frames, hop 512, Hann window,
	// Elpida's in-place FFT, magnitudes in dB. Bytes = PCM bytes.
	struct Spectrogram : Workload
	{
		std::vector<unsigned char> pcm = ReadBytes("audio-mono.s16");
		std::vector<Float> window = std::vector<Float>(2048), out;
		std::vector<std::complex<Float>> frame = std::vector<std::complex<Float>>(2048);
		Spectrogram()
		{
			for (std::size_t i = 0; i < window.size(); ++i) window[i] = Float(0.5 - 0.5 * std::cos(2 * 3.14159265358979 * i / (window.size() - 1)));
			out.resize((pcm.size() / 2 / 512) * 1025);
		}
		void Iterate() override
		{
			const auto* s = reinterpret_cast<const std::int16_t*>(pcm.data());
			const std::size_t n = pcm.size() / 2;
			std::size_t f = 0;
			for (std::size_t start = 0; start + 2048 <= n; start += 512, ++f)
			{
				for (std::size_t i = 0; i < 2048; ++i) frame[i] = std::complex<Float>(s[start + i] * (Float(1) / 32768) * window[i], 0);
				Math::FFTCalculator::CalculateFFTInPlace(frame);
				for (std::size_t k = 0; k <= 1024; ++k) out[f * 1025 + k] = Float(10) * std::log10(std::norm(frame[k]) + Float(1e-12));
			}
		}
		std::size_t Bytes() const override { return pcm.size(); }
	};

	// FLAC decode of the same 10 s in stereo (ffmpeg, compression level 5) to 16-bit PCM. Bytes = FLAC bytes.
	struct FlacDecode : Workload
	{
		std::vector<unsigned char> in = ReadBytes("audio.flac");
		std::vector<drflac_int16> out;
		void Iterate() override
		{
			drflac* f = drflac_open_memory(in.data(), in.size(), nullptr);
			if (!f) throw ElpidaException("flac open");
			out.resize((std::size_t)f->totalPCMFrameCount * f->channels);
			auto got = drflac_read_pcm_frames_s16(f, f->totalPCMFrameCount, out.data());
			drflac_close(f);
			if (got != out.size() / 2) throw ElpidaException("flac short read");
		}
		std::size_t Bytes() const override { return in.size(); }
	};

	// JPEG decode of the photo (1024x1030, quality 85, 269 KB) with stb_image, no SIMD. Bytes = JPEG bytes.
	struct JpegDecode : Workload
	{
		std::vector<unsigned char> in = ReadBytes(std::getenv("ELPIDA_CAND_JPEG") ? std::getenv("ELPIDA_CAND_JPEG") : "photo.jpg");	// test: smaller photo
		void Iterate() override
		{
			int w, h, c;
			unsigned char* p = stbi_load_from_memory(in.data(), (int)in.size(), &w, &h, &c, 3);
			if (!p) throw ElpidaException("jpeg decode");
			DoNotOptimize(p);
			stbi_image_free(p);
		}
		std::size_t Bytes() const override { return in.size(); }
	};

	// Photo editing on the decoded photo (1024x1030 RGB) in strips of 16 rows, as image libraries do to stay in cache:
	// Gaussian blur (sigma 2, 13 taps, separable, float) and unsharp mask (amount 0.6) into the sharpened image, then a
	// 2x bilinear downscale of it. Bytes = RGB input bytes.
	struct PhotoFilters : Workload
	{
		static constexpr int Strip = 16, R = 6;
		int w = 0, h = 0;
		std::vector<unsigned char> rgb, sharp, small;
		std::vector<float> tmp, kernel;
		PhotoFilters()
		{
			auto png = ReadBytes("photo.png");
			int c;
			unsigned char* p = stbi_load_from_memory(png.data(), (int)png.size(), &w, &h, &c, 3);
			if (!p) throw ElpidaException("png decode");
			rgb.assign(p, p + (std::size_t)w * h * 3);
			stbi_image_free(p);
			tmp.resize((std::size_t)(Strip + 2 * R) * w * 3); sharp.resize(rgb.size()); small.resize((std::size_t)(w / 2) * (h / 2) * 3);
			float sum = 0;
			for (int i = -R; i <= R; ++i) { kernel.push_back(std::exp(-i * i / 8.0f)); sum += kernel.back(); }
			for (auto& k : kernel) k /= sum;
		}
		void Iterate() override
		{
			for (int y0 = 0; y0 < h; y0 += Strip)
			{
				const int y1 = y0 + Strip < h ? y0 + Strip : h;
				// horizontal pass for the strip and its halo rows (clamped at the edges)
				for (int y = y0 - R; y < y1 + R; ++y)
				{
					const int sy = y < 0 ? 0 : (y >= h ? h - 1 : y);
					float* t = &tmp[(std::size_t)(y - y0 + R) * w * 3];
					for (int x = 0; x < w; ++x)
						for (int c = 0; c < 3; ++c)
						{
							float a = 0;
							for (int i = -R; i <= R; ++i) { int xx = x + i < 0 ? 0 : (x + i >= w ? w - 1 : x + i); a += kernel[i + R] * rgb[((std::size_t)sy * w + xx) * 3 + c]; }
							t[x * 3 + c] = a;
						}
				}
				// vertical pass and unsharp mask
				for (int y = y0; y < y1; ++y)
					for (int x = 0; x < w; ++x)
						for (int c = 0; c < 3; ++c)
						{
							float a = 0;
							for (int i = -R; i <= R; ++i) a += kernel[i + R] * tmp[((std::size_t)(y + i - y0 + R) * w + x) * 3 + c];
							std::size_t o = ((std::size_t)y * w + x) * 3 + c;
							float v = rgb[o] + 0.6f * (rgb[o] - a);
							sharp[o] = (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v + 0.5f));
						}
			}
			const int sw = w / 2, sh = h / 2;
			for (int y = 0; y < sh; ++y)
				for (int x = 0; x < sw; ++x)
				{
					float fx = x * 2 + 0.5f, fy = y * 2 + 0.5f;
					int x0 = (int)fx, yy0 = (int)fy, x1 = x0 + 1 < w ? x0 + 1 : x0, yy1 = yy0 + 1 < h ? yy0 + 1 : yy0;
					float ax = fx - x0, ay = fy - yy0;
					for (int c = 0; c < 3; ++c)
					{
						auto P = [&](int xx, int yy) { return (float)sharp[((std::size_t)yy * w + xx) * 3 + c]; };
						float v = (P(x0, yy0) * (1 - ax) + P(x1, yy0) * ax) * (1 - ay) + (P(x0, yy1) * (1 - ax) + P(x1, yy1) * ax) * ay;
						small[((std::size_t)y * sw + x) * 3 + c] = (unsigned char)(v + 0.5f);
					}
				}
		}
		std::size_t Bytes() const override { return rgb.size(); }
	};

	// Box2D 3.2 (scalar, one worker): a pyramid of 30 rows of boxes (465) on the ground and 100 circles dropped on it,
	// 120 steps of 1/60 s with 4 sub-steps; the world is built and destroyed in each iteration. Unit = iterations.
	struct Physics : Workload
	{
		void Iterate() override
		{
			b2WorldDef def = b2DefaultWorldDef();
			def.workerCount = 1;
			b2WorldId world = b2CreateWorld(&def);
			b2BodyDef groundDef = b2DefaultBodyDef();
			b2BodyId ground = b2CreateBody(world, &groundDef);
			b2ShapeDef shapeDef = b2DefaultShapeDef();
			b2Polygon groundBox = b2MakeBox(100.0f, 1.0f);
			b2CreatePolygonShape(ground, &shapeDef, &groundBox);
			b2Polygon box = b2MakeBox(0.5f, 0.5f);
			b2Circle circle = { { 0.0f, 0.0f }, 0.4f };
			const int rows = std::getenv("ELPIDA_CAND_ROWS") ? std::atoi(std::getenv("ELPIDA_CAND_ROWS")) : 30;	// test: smaller scene
			for (int row = 0; row < rows; ++row)
				for (int i = 0; i < rows - row; ++i)
				{
					b2BodyDef bd = b2DefaultBodyDef();
					bd.type = b2_dynamicBody;
					bd.position = { (i - (rows - row) * 0.5f) * 1.05f, 1.5f + row * 1.0f };
					b2BodyId b = b2CreateBody(world, &bd);
					b2CreatePolygonShape(b, &shapeDef, &box);
				}
			const int circles = rows * 10 / 3;
			for (int i = 0; i < circles; ++i)
			{
				b2BodyDef bd = b2DefaultBodyDef();
				bd.type = b2_dynamicBody;
				bd.position = { -15.0f + (i % 20) * 1.5f, 40.0f + (i / 20) * 1.5f };
				b2BodyId b = b2CreateBody(world, &bd);
				b2CreateCircleShape(b, &shapeDef, &circle);
			}
			for (int s = 0; s < 120; ++s) b2World_Step(world, 1.0f / 60.0f, 4);
			b2DestroyWorld(world);
		}
		std::size_t Bytes() const override { return 1; }
	};

	// Route finding on the drivable roads of central Cambridge, UK (OpenStreetMap, ODbL; 25,285 nodes, 26,452 road
	// segments, both directions): 50 A* queries between fixed pseudo-random node pairs, straight-line heuristic.
	struct Routes : Workload
	{
		std::vector<float> x, y;
		std::vector<std::uint32_t> first, to;
		std::vector<float> len, g;
		std::vector<std::uint32_t> stamp;
		std::vector<std::pair<float, std::uint32_t>> heap;
		std::uint32_t epoch = 0;
		std::vector<std::pair<std::uint32_t, std::uint32_t>> queries;
		Routes()
		{
			auto text = ReadBytes(std::getenv("ELPIDA_CAND_ROADS") ? std::getenv("ELPIDA_CAND_ROADS") : "roads.txt");	// test: smaller network
			text.push_back(0);
			char* p = reinterpret_cast<char*>(text.data());
			std::size_t n = std::strtoul(p, &p, 10), m = std::strtoul(p, &p, 10);
			x.resize(n); y.resize(n);
			const double lat0 = 52.2 * 3.14159265358979 / 180;
			for (std::size_t i = 0; i < n; ++i)
			{
				double la = std::strtol(p, &p, 10) * 1e-7, lo = std::strtol(p, &p, 10) * 1e-7;
				y[i] = (float)(la * 111195.0); x[i] = (float)(lo * 111195.0 * std::cos(lat0));	// metres
			}
			std::vector<std::pair<std::uint32_t, std::uint32_t>> e;
			for (std::size_t i = 0; i < m; ++i)
			{
				std::uint32_t a = std::strtoul(p, &p, 10), b = std::strtoul(p, &p, 10);
				e.push_back({ a, b }); e.push_back({ b, a });
			}
			first.assign(n + 1, 0);
			for (auto& [a, b] : e) first[a + 1]++;
			for (std::size_t i = 0; i < n; ++i) first[i + 1] += first[i];
			to.resize(e.size()); len.resize(e.size());
			auto fill = first;
			for (auto& [a, b] : e) { auto k = fill[a]++; to[k] = b; len[k] = std::hypot(x[a] - x[b], y[a] - y[b]); }
			g.resize(n); stamp.assign(n, 0);
			std::uint32_t seed = 12345;
			for (int i = 0; i < 50; ++i)
			{
				seed = seed * 1664525u + 1013904223u; std::uint32_t a = (seed >> 8) % n;
				seed = seed * 1664525u + 1013904223u; std::uint32_t b = (seed >> 8) % n;
				queries.push_back({ a, b });
			}
		}
		float Route(std::uint32_t s, std::uint32_t t)
		{
			++epoch;
			auto H = [&](std::uint32_t v) { return std::hypot(x[v] - x[t], y[v] - y[t]); };
			auto cmp = [](const auto& a, const auto& b) { return a.first > b.first; };
			heap.clear();
			g[s] = 0; stamp[s] = epoch;
			heap.push_back({ H(s), s });
			while (!heap.empty())
			{
				std::pop_heap(heap.begin(), heap.end(), cmp);
				auto [f, v] = heap.back();
				heap.pop_back();
				if (v == t) return g[t];
				if (f - H(v) > g[v] + 0.01f) continue;	// stale entry
				for (auto k = first[v]; k < first[v + 1]; ++k)
				{
					auto u = to[k];
					float ng = g[v] + len[k];
					if (stamp[u] != epoch || ng < g[u])
					{
						stamp[u] = epoch; g[u] = ng;
						heap.push_back({ ng + H(u), u });
						std::push_heap(heap.begin(), heap.end(), cmp);
					}
				}
			}
			return -1;
		}
		void Iterate() override
		{
			float total = 0;
			for (auto& [a, b] : queries) total += Route(a, b);
			DoNotOptimize(total);
		}
		std::size_t Bytes() const override { return 1; }
	};

	std::unique_ptr<Workload> MakeBatch3(int kind)
	{
		switch (kind)
		{
		case 11: return std::make_unique<Spectrogram>();
		case 12: return std::make_unique<FlacDecode>();
		case 13: return std::make_unique<JpegDecode>();
		case 14: return std::make_unique<PhotoFilters>();
		case 15: return std::make_unique<Physics>();
		default: return std::make_unique<Routes>();
		}
	}
}
