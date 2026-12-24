// TEST-ONLY candidate: AV1 decoding with dav1d 1.5.5 (C only, 8-bit, one thread, no frame delay). The input is an IVF
// file of 96 frames (4 s) of the Sintel trailer encoded with SVT-AV1 (inputs/sources.txt). One Iterate: a new decoder,
// every frame sent and every picture taken (as a player that decodes but does not display), the decoder closed. The
// first Iterate prints the frame count and an FNV-1a hash of every decoded picture's planes, as a check.
#include "Workload.hpp"

#include <dav1d/dav1d.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <utility>

namespace Elpida::Benchmarks::Candidates4
{
	namespace
	{
		void NoFree(const uint8_t*, void*) { }

		class Av1Decode final : public Workload
		{
		public:
			explicit Av1Decode(std::string file) : _file(std::move(file))
			{
				_ivf = ReadInput(_file);
				if (_ivf.size() < 32 || std::memcmp(_ivf.data(), "DKIF", 4) != 0) throw ElpidaException(_file, ": not IVF");
				std::size_t pos = _ivf[6] | (_ivf[7] << 8);
				while (pos + 12 <= _ivf.size())
				{
					const std::size_t size = _ivf[pos] | (_ivf[pos + 1] << 8) | (_ivf[pos + 2] << 16) |
							(std::size_t(_ivf[pos + 3]) << 24);
					pos += 12;
					if (pos + size > _ivf.size()) throw ElpidaException(_file, ": truncated");
					_frames.emplace_back(pos, size);
					pos += size;
				}
			}

			void Iterate() override
			{
				Dav1dSettings settings;
				dav1d_default_settings(&settings);
				settings.n_threads = 1;
				settings.max_frame_delay = 1;
				Dav1dContext* ctx = nullptr;
				if (dav1d_open(&ctx, &settings) < 0) throw ElpidaException("dav1d_open failed");
				std::size_t pictures = 0;
				for (const auto& [offset, size]: _frames)
				{
					Dav1dData data;
					dav1d_data_wrap(&data, _ivf.data() + offset, size, NoFree, nullptr);
					while (data.sz > 0)
					{
						const int r = dav1d_send_data(ctx, &data);
						if (r < 0 && r != DAV1D_ERR(EAGAIN)) throw ElpidaException("dav1d_send_data failed");
						Take(ctx, pictures);
					}
				}
				for (;;)
				{
					const std::size_t before = pictures;
					Take(ctx, pictures);
					if (pictures == before) break;
				}
				dav1d_close(&ctx);
				if (!_reported)
				{
					_reported = true;
					std::fprintf(stderr, "av1 %s: frames %zu pictures %zu hash %016llx\n", _file.c_str(), _frames.size(),
							pictures, (unsigned long long)_hash);
				}
				if (pictures != _frames.size()) throw ElpidaException("dav1d: ", pictures, " pictures");
			}

			std::size_t Amount() const override { return _frames.size(); }

		private:
			void Take(Dav1dContext* ctx, std::size_t& pictures)
			{
				Dav1dPicture picture {};
				while (dav1d_get_picture(ctx, &picture) == 0)
				{
					++pictures;
					if (!_reported) Hash(picture);
					dav1d_picture_unref(&picture);
				}
			}

			void Hash(const Dav1dPicture& p)
			{
				const int w[3] = { p.p.w, (p.p.w + 1) >> 1, (p.p.w + 1) >> 1 };
				const int h[3] = { p.p.h, (p.p.h + 1) >> 1, (p.p.h + 1) >> 1 };
				for (int plane = 0; plane < 3; ++plane)
				{
					const auto* row = static_cast<const uint8_t*>(p.data[plane]);
					const std::ptrdiff_t stride = p.stride[plane ? 1 : 0];
					for (int y = 0; y < h[plane]; ++y, row += stride)
						for (int x = 0; x < w[plane]; ++x) _hash = (_hash ^ row[x]) * 0x100000001b3ULL;
				}
			}

			std::string _file;
			std::vector<unsigned char> _ivf;
			std::vector<std::pair<std::size_t, std::size_t>> _frames;
			std::uint64_t _hash = 0xcbf29ce484222325ULL;
			bool _reported = false;
		};
	}

	std::unique_ptr<Workload> MakeAv1Decode1080() { return std::make_unique<Av1Decode>("sintel-1080p.ivf"); }
	std::unique_ptr<Workload> MakeAv1Decode720() { return std::make_unique<Av1Decode>("sintel-720p.ivf"); }
}
