// TEST-ONLY batch B: H.264 decoding with openh264 (its own file: its headers clash with x264.h).
#include "Workload.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <codec_api.h>

#include <cstring>

namespace Elpida::Benchmarks::Candidates2
{
	// H.264 decoding: 4 s of Big Buck Bunny (Blender Foundation, CC BY 3.0) at 1280x720, 24 fps, 96 frames, encoded by
	// ffmpeg/libx264 as Constrained Baseline (preset medium, CRF 23; no B-frames, CAVLC), the video-call profile
	// openh264 is made for (WebRTC), decoded NAL by NAL as a call client does. openh264 decodes streams with B-frames
	// inexactly (2026-12-16 check against ffmpeg), so High profile with B-frames is not used. A new decoder per
	// iteration. Amount = frames.
	struct H264Decode : Workload
	{
		std::vector<unsigned char> in = ReadInput("bbb-720p-4s.h264");
		std::vector<std::pair<std::size_t, std::size_t>> nals;	// offset, length (start code included)
		int frames = 0;
		H264Decode()
		{
			std::vector<std::size_t> starts;
			for (std::size_t i = 0; i + 3 <= in.size(); ++i)
				if (in[i] == 0 && in[i + 1] == 0 && in[i + 2] == 1)
				{
					starts.push_back(i > 0 && in[i - 1] == 0 ? i - 1 : i);
					i += 2;
				}
			for (std::size_t k = 0; k < starts.size(); ++k)
				nals.emplace_back(starts[k], (k + 1 < starts.size() ? starts[k + 1] : in.size()) - starts[k]);
			Decode(std::getenv("CAND_H264_DUMP"));
			if (frames != 96) throw ElpidaException("h264 decoded ", std::to_string(frames), " frames");
		}
		void Decode(const char* dumpPath)
		{
			FILE* dump = dumpPath ? std::fopen(dumpPath, "wb") : nullptr;
			ISVCDecoder* d = nullptr;
			if (WelsCreateDecoder(&d) != 0 || !d) throw ElpidaException("h264 create");
			SDecodingParam param;
			std::memset(&param, 0, sizeof param);
			param.sVideoProperty.eVideoBsType = VIDEO_BITSTREAM_AVC;
			if (d->Initialize(&param) != 0) throw ElpidaException("h264 init");
			int count = 0;
			auto output = [&](unsigned char** dst, const SBufferInfo& info)
			{
				if (info.iBufferStatus != 1) return;
				++count;
				if (dump)
				{
					const int w = info.UsrData.sSystemBuffer.iWidth, h = info.UsrData.sSystemBuffer.iHeight;
					for (int p = 0; p < 3; ++p)
						for (int y = 0; y < (p ? h / 2 : h); ++y)
							std::fwrite(dst[p] + y * info.UsrData.sSystemBuffer.iStride[p ? 1 : 0], 1, p ? w / 2 : w, dump);
				}
			};
			for (const auto& [offset, length] : nals)
			{
				unsigned char* dst[3] = {};
				SBufferInfo info;
				std::memset(&info, 0, sizeof info);
				d->DecodeFrameNoDelay(in.data() + offset, (int)length, dst, &info);
				output(dst, info);
			}
			int remaining = 0;
			d->GetOption(DECODER_OPTION_NUM_OF_FRAMES_REMAINING_IN_BUFFER, &remaining);
			for (int k = 0; k < remaining; ++k)
			{
				unsigned char* dst[3] = {};
				SBufferInfo info;
				std::memset(&info, 0, sizeof info);
				d->FlushFrame(dst, &info);
				output(dst, info);
			}
			d->Uninitialize();
			WelsDestroyDecoder(d);
			if (dump) std::fclose(dump);
			frames = count;
		}
		void Iterate() override
		{
			Decode(nullptr);
			DoNotOptimize(frames);
		}
		std::size_t Amount() const override { return 96; }
	};

	std::unique_ptr<Workload> MakeH264Decode() { return std::make_unique<H264Decode>(); }
}
