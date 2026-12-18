// TEST-ONLY batch C: ML inference, MobileNetV2 1.0 (ONNX model zoo, mobilenetv2-12, float) compiled to plain C by
// onnx2c (its final reshape made static: batch 1). 224x224 is the candidate; 160 and 112 (same weights, the input set
// smaller by resize-input.py) are only for the memory check.
#include "Workload.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <cmath>
#include <cstring>

extern "C" void entry(const float tensor_input[1][3][224][224], float tensor_output[1][1000]);
extern "C" void entry_160(const float tensor_input[1][3][160][160], float tensor_output[1][1000]);
extern "C" void entry_112(const float tensor_input[1][3][112][112], float tensor_output[1][1000]);

namespace Elpida::Benchmarks::Candidates2
{
	// Image classification: the photo of the image benchmarks (NASA AS11-40-5903), scaled and center-cropped to SIZE,
	// ImageNet-normalized, classified once per iteration, as a photo app tags a picture. Amount = inferences.
	template <int Size>
	struct ImageClassification : Workload
	{
		using Entry = void (*)(const float[1][3][Size][Size], float[1][1000]);
		Entry run;
		std::vector<unsigned char> raw;
		float input[1][3][Size][Size];
		float output[1][1000];
		ImageClassification(Entry e, const char* file) : run(e), raw(ReadInput(file))
		{
			if (raw.size() != sizeof input) throw ElpidaException("mobilenet input size");
			std::memcpy(input, raw.data(), sizeof input);
			run(input, output);
			for (float v : output[0])
				if (!std::isfinite(v)) throw ElpidaException("mobilenet output not finite");
			if (const char* dump = std::getenv("CAND_ML_DUMP"))
			{
				FILE* f = std::fopen(dump, "wb");
				std::fwrite(output, sizeof output, 1, f);
				std::fclose(f);
			}
		}
		void Iterate() override
		{
			run(input, output);
			DoNotOptimize(output[0][0]);
		}
		std::size_t Amount() const override { return 1; }
	};

	std::unique_ptr<Workload> MakeImageClassification()
	{
		return std::make_unique<ImageClassification<224>>(entry, "mobilenet-input.f32");
	}
	std::unique_ptr<Workload> MakeImageClassification160()
	{
		return std::make_unique<ImageClassification<160>>(entry_160, "mobilenet-input-160.f32");
	}
	std::unique_ptr<Workload> MakeImageClassification112()
	{
		return std::make_unique<ImageClassification<112>>(entry_112, "mobilenet-input-112.f32");
	}
}
