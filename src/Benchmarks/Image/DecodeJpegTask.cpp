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

#include "DecodeJpegTask.hpp"
#include "ImageTaskData.hpp"
#include "ImageBenchmarksConfig.hpp"

#include "Elpida/Core/ElpidaException.hpp"

#include "stb_image.h"

#include <cstring>

namespace Elpida::Benchmarks::Image
{
	DecodeJpegTask::~DecodeJpegTask() = default;

	void DecodeJpegTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		int width, height, channels;
		if (stbi_info_from_memory(_input->GetData(), static_cast<int>(_input->GetSize()), &width, &height, &channels) == 0)
		{
			throw ElpidaException("Failed to read the JPEG image: ", stbi_failure_reason());
		}
		_output = std::make_shared<ImageTaskData>(_input->GetAllocator(), width, height, 3, sizeof(IntChannel));
		_output->Allocate(static_cast<Size>(width) * height * 3);
	}

	SharedPtr<AbstractTaskData> DecodeJpegTask::Finalize()
	{
		int width, height, channels;
		unsigned char* pixels = stbi_load_from_memory(_input->GetData(), static_cast<int>(_input->GetSize()), &width,
				&height, &channels, 3);
		if (pixels == nullptr)
		{
			throw ElpidaException("Failed to decode the JPEG image: ", stbi_failure_reason());
		}
		std::memcpy(_output->GetData(), pixels, _output->GetSize());
		stbi_image_free(pixels);
		return std::move(_output);
	}

	Size DecodeJpegTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void DecodeJpegTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		const auto input = _input->GetData();
		const auto inputSize = static_cast<int>(_input->GetSize());
		Exec([&]()
		{
			int width, height, channels;
			unsigned char* pixels = stbi_load_from_memory(input, inputSize, &width, &height, &channels, 3);
			if (pixels == nullptr)
			{
				throw ElpidaException("Failed to decode the JPEG image: ", stbi_failure_reason());
			}
			stbi_image_free(pixels);
		});
	}

	TaskInfo DecodeJpegTask::DoGetInfo() const
	{
		return {
				"JPEG decoding",
				"Decodes a JPEG image to RGB pixels with stb_image",
				"B",
				"The rate of decoding (JPEG bytes)",
				ResultType::Throughput
		};
	}

	Size DecodeJpegTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> DecodeJpegTask::DoDuplicate() const
	{
		return std::make_unique<DecodeJpegTask>();
	}
} // Elpida::Benchmarks::Image
