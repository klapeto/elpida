/*
 *  Copyright (c) 2026  Ioannis Panagiotopoulos
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "PhotoFiltersTask.hpp"
#include "ImageTaskData.hpp"
#include "ImageBenchmarksConfig.hpp"

#include "Elpida/Core/ElpidaException.hpp"

#include <cmath>

namespace Elpida::Benchmarks::Image
{
	// Unsharp mask: sharpened = original + Amount * (original - blurred)
	static constexpr float Amount = 0.6f;

	PhotoFiltersTask::~PhotoFiltersTask() = default;

	void PhotoFiltersTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		auto image = std::dynamic_pointer_cast<ImageTaskData>(inputData);
		if (image == nullptr || image->GetChannels() != Channels || image->GetBytesPerChannel() != sizeof(IntChannel))
		{
			throw ElpidaException("PhotoFiltersTask requires an 8-bit RGBA image");
		}
		_input = std::move(inputData);
		_width = static_cast<int>(image->GetWidth());
		_height = static_cast<int>(image->GetHeight());

		_sharpened.resize(static_cast<std::size_t>(_width) * _height * Channels);
		_strip.resize(static_cast<std::size_t>(StripRows + 2 * Radius) * _width * Channels);
		_output = std::make_shared<ImageTaskData>(_input->GetAllocator(), _width / 2, _height / 2, Channels,
				sizeof(IntChannel));
		_output->Allocate(static_cast<Size>(_width / 2) * (_height / 2) * Channels);

		// Gaussian, sigma 2
		float sum = 0.0f;
		for (int i = -Radius; i <= Radius; ++i)
		{
			_kernel[i + Radius] = std::exp(static_cast<float>(-i * i) / 8.0f);
			sum += _kernel[i + Radius];
		}
		for (auto& k: _kernel)
		{
			k /= sum;
		}
	}

	SharedPtr<AbstractTaskData> PhotoFiltersTask::Finalize()
	{
		return std::move(_output);
	}

	Size PhotoFiltersTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void PhotoFiltersTask::BlurAndSharpen()
	{
		const unsigned char* source = _input->GetData();
		const int width = _width;
		const int height = _height;
		const std::size_t rowSize = static_cast<std::size_t>(width) * Channels;

		// In strips of rows, as image libraries do to stay in cache: the horizontal pass of the strip and the rows
		// around it (clamped at the edges), then the vertical pass and the unsharp mask
		for (int stripStart = 0; stripStart < height; stripStart += StripRows)
		{
			const int stripEnd = stripStart + StripRows < height ? stripStart + StripRows : height;
			for (int y = stripStart - Radius; y < stripEnd + Radius; ++y)
			{
				const int sourceY = y < 0 ? 0 : (y >= height ? height - 1 : y);
				const unsigned char* row = source + sourceY * rowSize;
				float* blurred = &_strip[(y - stripStart + Radius) * rowSize];
				for (int x = 0; x < width; ++x)
				{
					for (int c = 0; c < Channels; ++c)
					{
						float value = 0.0f;
						for (int i = -Radius; i <= Radius; ++i)
						{
							const int sourceX = x + i < 0 ? 0 : (x + i >= width ? width - 1 : x + i);
							value += _kernel[i + Radius] * row[sourceX * Channels + c];
						}
						blurred[x * Channels + c] = value;
					}
				}
			}

			for (int y = stripStart; y < stripEnd; ++y)
			{
				const unsigned char* row = source + y * rowSize;
				unsigned char* sharpened = &_sharpened[y * rowSize];
				for (std::size_t x = 0; x < rowSize; ++x)
				{
					float blurred = 0.0f;
					for (int i = -Radius; i <= Radius; ++i)
					{
						blurred += _kernel[i + Radius] * _strip[(y + i - stripStart + Radius) * rowSize + x];
					}
					const float value = row[x] + Amount * (row[x] - blurred);
					sharpened[x] = static_cast<unsigned char>(value < 0.0f ? 0.0f : (value > 255.0f ? 255.0f : value + 0.5f));
				}
			}
		}
	}

	void PhotoFiltersTask::Downscale()
	{
		// Half size, bilinear
		const int width = _width;
		const int height = _height;
		const int outputWidth = width / 2;
		const int outputHeight = height / 2;
		const unsigned char* source = _sharpened.data();
		unsigned char* output = _output->GetData();
		for (int y = 0; y < outputHeight; ++y)
		{
			const float sourceY = y * 2 + 0.5f;
			const int y0 = static_cast<int>(sourceY);
			const int y1 = y0 + 1 < height ? y0 + 1 : y0;
			const float weightY = sourceY - y0;
			for (int x = 0; x < outputWidth; ++x)
			{
				const float sourceX = x * 2 + 0.5f;
				const int x0 = static_cast<int>(sourceX);
				const int x1 = x0 + 1 < width ? x0 + 1 : x0;
				const float weightX = sourceX - x0;
				for (int c = 0; c < Channels; ++c)
				{
					const auto at = [&](int px, int py)
					{
						return static_cast<float>(source[(static_cast<std::size_t>(py) * width + px) * Channels + c]);
					};
					const float value = (at(x0, y0) * (1 - weightX) + at(x1, y0) * weightX) * (1 - weightY)
										+ (at(x0, y1) * (1 - weightX) + at(x1, y1) * weightX) * weightY;
					output[(static_cast<std::size_t>(y) * outputWidth + x) * Channels + c] = static_cast<unsigned char>(value + 0.5f);
				}
			}
		}
	}

	void PhotoFiltersTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			BlurAndSharpen();
			Downscale();
		});
	}

	TaskInfo PhotoFiltersTask::DoGetInfo() const
	{
		return {
				"Photo filters",
				"Blurs, sharpens (unsharp mask) and downscales an RGBA photo",
				"B",
				"The rate of filtering (input pixel bytes)",
				ResultType::Throughput
		};
	}

	Size PhotoFiltersTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> PhotoFiltersTask::DoDuplicate() const
	{
		return std::make_unique<PhotoFiltersTask>();
	}
} // Elpida::Benchmarks::Image
