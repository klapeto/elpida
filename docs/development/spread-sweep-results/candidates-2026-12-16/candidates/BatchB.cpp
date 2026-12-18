// TEST-ONLY batch B: H.264 encoding (x264, single- and multi-threaded), Opus encoding,
// WebP encoding.
#include "Workload.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <x264.h>
#include <opus.h>
#include <webp/encode.h>

#include <cstdint>
#include <cstring>
#include <thread>

namespace Elpida::Benchmarks::Candidates2
{
	// H.264 encoding: x264 encodes the same 4 s as raw 1280x720 I420 (48 frames single-threaded, 96 multi-threaded)
	// with preset CAND_X264_PRESET (default veryfast, the streaming default), CRF 23, High profile, as a recorder or
	// streamer does. Single-threaded: 1 thread, no sliced threads. Multi-threaded: x264's frame threads, one per logical
	// processor (CAND_X264_THREADS). A new encoder per iteration. Amount = frames.
	struct X264Encode : Workload
	{
		static constexpr int W = 1280, H = 720;
		std::vector<unsigned char> raw = ReadInput("bbb-720p-4s.yuv");
		int frames;
		int threads;
		std::size_t bytes = 0;
		explicit X264Encode(bool multi)
			: frames(multi ? 96 : 48),
			  threads(multi ? (int)EnvInt("CAND_X264_THREADS", (long)std::thread::hardware_concurrency()) : 1)
		{
		}
		void Iterate() override
		{
			x264_param_t p;
			const char* preset = std::getenv("CAND_X264_PRESET");
			if (x264_param_default_preset(&p, preset ? preset : "veryfast", nullptr) < 0) throw ElpidaException("x264 preset");
			p.i_width = W;
			p.i_height = H;
			p.i_csp = X264_CSP_I420;
			p.i_fps_num = 24;
			p.i_fps_den = 1;
			p.i_threads = threads;
			p.i_lookahead_threads = threads == 1 ? 1 : X264_THREADS_AUTO;
			p.b_sliced_threads = 0;
			p.i_log_level = X264_LOG_NONE;
			p.rc.i_rc_method = X264_RC_CRF;
			p.rc.f_rf_constant = 23;
			if (x264_param_apply_profile(&p, "high") < 0) throw ElpidaException("x264 profile");
			x264_t* h = x264_encoder_open(&p);
			if (!h) throw ElpidaException("x264 open");
			x264_picture_t pic, out;
			x264_picture_init(&pic);
			pic.img.i_csp = X264_CSP_I420;
			pic.img.i_plane = 3;
			pic.img.i_stride[0] = W;
			pic.img.i_stride[1] = pic.img.i_stride[2] = W / 2;
			x264_nal_t* nal;
			int nalCount;
			std::size_t total = 0;
			const std::size_t frameSize = W * H * 3 / 2;
			for (int i = 0; i < frames; ++i)
			{
				unsigned char* f = raw.data() + (std::size_t)i * frameSize;
				pic.img.plane[0] = f;
				pic.img.plane[1] = f + W * H;
				pic.img.plane[2] = f + W * H + W * H / 4;
				pic.i_pts = i;
				const int n = x264_encoder_encode(h, &nal, &nalCount, &pic, &out);
				if (n < 0) throw ElpidaException("x264 encode");
				total += n;
			}
			while (x264_encoder_delayed_frames(h))
			{
				const int n = x264_encoder_encode(h, &nal, &nalCount, nullptr, &out);
				if (n < 0) throw ElpidaException("x264 flush");
				total += n;
			}
			x264_encoder_close(h);
			bytes = total;
			DoNotOptimize(bytes);
		}
		std::size_t Amount() const override { return frames; }
	};

	// Opus encoding: the 10 s Figaro overture recording (public domain, the FLAC decoding input) resampled to 48 kHz
	// stereo, encoded at 128 kbit/s (application audio, complexity 10, 20 ms frames) as a music or voice app does.
	// Amount = PCM bytes.
	struct OpusEncode : Workload
	{
		std::vector<unsigned char> pcm = ReadInput("audio-48k-stereo.s16");
		OpusEncoder* e = nullptr;
		unsigned char packet[4000];
		OpusEncode()
		{
			int err = 0;
			e = opus_encoder_create(48000, 2, OPUS_APPLICATION_AUDIO, &err);
			if (err != OPUS_OK) throw ElpidaException("opus create");
			opus_encoder_ctl(e, OPUS_SET_BITRATE(128000));
		}
		~OpusEncode() override { opus_encoder_destroy(e); }
		void Iterate() override
		{
			opus_encoder_ctl(e, OPUS_RESET_STATE);
			const auto* s = reinterpret_cast<const opus_int16*>(pcm.data());
			const std::size_t samples = pcm.size() / 4;
			int total = 0;
			for (std::size_t i = 0; i + 960 <= samples; i += 960)
			{
				const int n = opus_encode(e, s + i * 2, 960, packet, sizeof packet);
				if (n < 0) throw ElpidaException("opus encode");
				total += n;
			}
			DoNotOptimize(total);
		}
		std::size_t Amount() const override { return pcm.size(); }
	};

	// WebP encoding: the photo of the PNG/JPEG decoding benchmarks (1024x1030 RGB), lossy, quality 75 (cwebp's default,
	// method 4), as a site or app converting uploads. Amount = RGB bytes.
	struct WebpEncode : Workload
	{
		std::vector<unsigned char> rgb = ReadInput("photo.rgb");
		void Iterate() override
		{
			uint8_t* out = nullptr;
			const std::size_t n = WebPEncodeRGB(rgb.data(), 1024, 1030, 1024 * 3, 75.f, &out);
			if (n == 0) throw ElpidaException("webp encode");
			WebPFree(out);
		}
		std::size_t Amount() const override { return rgb.size(); }
	};

	std::unique_ptr<Workload> MakeX264Encode() { return std::make_unique<X264Encode>(false); }
	std::unique_ptr<Workload> MakeX264EncodeMT() { return std::make_unique<X264Encode>(true); }
	std::unique_ptr<Workload> MakeOpusEncode() { return std::make_unique<OpusEncode>(); }
	std::unique_ptr<Workload> MakeWebpEncode() { return std::make_unique<WebpEncode>(); }
}
