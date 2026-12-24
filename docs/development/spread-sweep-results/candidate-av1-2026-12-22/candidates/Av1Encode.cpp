// TEST-ONLY candidates: AV1 encoding with libaom 3.15.3 (generic C target, one thread). The source frames are the
// 720p clip of the decoding candidate (sintel-720p.ivf), decoded with dav1d at construction (not timed). One Iterate:
// a new encoder, the first N frames encoded, the encoder flushed and destroyed. Two configurations:
// - video call: AOM_USAGE_REALTIME, speed 8, CBR 1500 kbit/s, no lag (as WebRTC); 30 frames;
// - file: AOM_USAGE_GOOD_QUALITY, speed 6, constant quality (AOM_Q, cq-level 32), default lag; 12 frames.
// The first Iterate prints the packet count, the bytes and an FNV-1a hash of the bitstream, as a check.
#include "Workload.hpp"

#include <aom/aom_encoder.h>
#include <aom/aomcx.h>
#include <dav1d/dav1d.h>

#include <cerrno>
#include <cstdint>
#include <cstring>

namespace Elpida::Benchmarks::Candidates4
{
	namespace
	{
		void NoFree(const uint8_t*, void*) { }

		struct Frames
		{
			int w = 0, h = 0;
			std::vector<std::vector<uint8_t>> i420;	// contiguous Y, U, V per frame
		};

		Frames DecodeAll(const std::string& file, std::size_t limit)
		{
			const auto ivf = ReadInput(file);
			Frames out;
			Dav1dSettings s;
			dav1d_default_settings(&s);
			s.n_threads = 1;
			s.max_frame_delay = 1;
			Dav1dContext* ctx = nullptr;
			if (dav1d_open(&ctx, &s) < 0) throw ElpidaException("dav1d_open failed");
			auto take = [&]() {
				Dav1dPicture p {};
				while (dav1d_get_picture(ctx, &p) == 0)
				{
					out.w = p.p.w;
					out.h = p.p.h;
					const int cw = (out.w + 1) / 2, ch = (out.h + 1) / 2;
					std::vector<uint8_t> f(std::size_t(out.w) * out.h + 2 * std::size_t(cw) * ch);
					uint8_t* d = f.data();
					for (int y = 0; y < out.h; ++y, d += out.w)
						std::memcpy(d, static_cast<uint8_t*>(p.data[0]) + y * p.stride[0], out.w);
					for (int c = 1; c < 3; ++c)
						for (int y = 0; y < ch; ++y, d += cw)
							std::memcpy(d, static_cast<uint8_t*>(p.data[c]) + y * p.stride[1], cw);
					if (out.i420.size() < limit) out.i420.push_back(std::move(f));
					dav1d_picture_unref(&p);
				}
			};
			std::size_t pos = ivf[6] | (ivf[7] << 8);
			while (pos + 12 <= ivf.size())
			{
				const std::size_t size = ivf[pos] | (ivf[pos + 1] << 8) | (ivf[pos + 2] << 16) |
						(std::size_t(ivf[pos + 3]) << 24);
				pos += 12;
				Dav1dData data;
				dav1d_data_wrap(&data, ivf.data() + pos, size, NoFree, nullptr);
				while (data.sz > 0)
				{
					const int r = dav1d_send_data(ctx, &data);
					if (r < 0 && r != DAV1D_ERR(EAGAIN)) throw ElpidaException("dav1d_send_data failed");
					take();
				}
				pos += size;
			}
			take();
			dav1d_close(&ctx);
			if (out.i420.size() < limit) throw ElpidaException(file, ": too few frames");
			return out;
		}

		class Av1Encode final : public Workload
		{
		public:
			Av1Encode(bool realtime, std::size_t frames) : _realtime(realtime)
			{
				_src = DecodeAll("sintel-720p.ivf", std::size_t(EnvInt(realtime ? "CAND_AV1_RT_FRAMES" :
						"CAND_AV1_GOOD_FRAMES", long(frames))));
			}

			void Iterate() override
			{
				aom_codec_iface_t* iface = aom_codec_av1_cx();
				aom_codec_enc_cfg_t cfg;
				if (aom_codec_enc_config_default(iface, &cfg, _realtime ? AOM_USAGE_REALTIME : AOM_USAGE_GOOD_QUALITY))
					throw ElpidaException("aom_codec_enc_config_default failed");
				cfg.g_w = _src.w;
				cfg.g_h = _src.h;
				cfg.g_timebase = { 1, 24 };
				cfg.g_threads = 1;
				if (_realtime)
				{
					cfg.rc_end_usage = AOM_CBR;
					cfg.rc_target_bitrate = 1500;
					cfg.g_lag_in_frames = 0;
				}
				else
				{
					cfg.rc_end_usage = AOM_Q;
				}
				aom_codec_ctx_t ctx;
				if (aom_codec_enc_init(&ctx, iface, &cfg, 0)) throw ElpidaException("aom_codec_enc_init failed");
				aom_codec_control(&ctx, AOME_SET_CPUUSED, _realtime ? 8 : 6);
				if (!_realtime) aom_codec_control(&ctx, AOME_SET_CQ_LEVEL, 32);
				aom_image_t img;
				for (std::size_t i = 0; i < _src.i420.size(); ++i)
				{
					aom_img_wrap(&img, AOM_IMG_FMT_I420, _src.w, _src.h, 1, _src.i420[i].data());
					if (aom_codec_encode(&ctx, &img, aom_codec_pts_t(i), 1, 0))
						throw ElpidaException("aom_codec_encode: ", aom_codec_error_detail(&ctx));
					Drain(ctx);
				}
				for (;;)
				{
					if (aom_codec_encode(&ctx, nullptr, 0, 1, 0)) throw ElpidaException("aom_codec_encode flush failed");
					if (!Drain(ctx)) break;
				}
				aom_codec_destroy(&ctx);
				if (!_reported)
				{
					_reported = true;
					std::fprintf(stderr, "av1enc %s: frames %zu packets %zu bytes %zu hash %016llx\n",
							_realtime ? "realtime" : "good", _src.i420.size(), _packets, _bytes,
							(unsigned long long)_hash);
				}
			}

			std::size_t Amount() const override { return _src.i420.size(); }

		private:
			bool Drain(aom_codec_ctx_t& ctx)
			{
				bool any = false;
				aom_codec_iter_t iter = nullptr;
				while (const aom_codec_cx_pkt_t* pkt = aom_codec_get_cx_data(&ctx, &iter))
				{
					if (pkt->kind != AOM_CODEC_CX_FRAME_PKT) continue;
					any = true;
					if (_reported) continue;
					++_packets;
					_bytes += pkt->data.frame.sz;
					const auto* b = static_cast<const uint8_t*>(pkt->data.frame.buf);
					for (std::size_t k = 0; k < pkt->data.frame.sz; ++k) _hash = (_hash ^ b[k]) * 0x100000001b3ULL;
				}
				return any;
			}

			bool _realtime;
			Frames _src;
			std::size_t _packets = 0, _bytes = 0;
			std::uint64_t _hash = 0xcbf29ce484222325ULL;
			bool _reported = false;
		};
	}

	std::unique_ptr<Workload> MakeAv1EncodeRealtime() { return std::make_unique<Av1Encode>(true, 30); }
	std::unique_ptr<Workload> MakeAv1EncodeGood() { return std::make_unique<Av1Encode>(false, 12); }
}
