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

#include "DecodePngTask.hpp"
#include "ImageTaskData.hpp"
#include "ImageBenchmarksConfig.hpp"

#include "Elpida/Core/ElpidaException.hpp"

#include <png.h>

namespace Elpida::Benchmarks::Image
{
	DecodePngTask::~DecodePngTask() = default;

	void DecodePngTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);

		png_image image{};
		image.version = PNG_IMAGE_VERSION;
		if (png_image_begin_read_from_memory(&image, _input->GetData(), _input->GetSize()) == 0)
		{
			throw ElpidaException("Failed to read the PNG image: ", image.message);
		}
		image.format = PNG_FORMAT_RGB;
		_output = std::make_shared<ImageTaskData>(_input->GetAllocator(), image.width, image.height, 3,
				sizeof(IntChannel));
		_output->Allocate(PNG_IMAGE_SIZE(image));
		png_image_free(&image);
	}

	SharedPtr<AbstractTaskData> DecodePngTask::Finalize()
	{
		return std::move(_output);
	}

	Size DecodePngTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void DecodePngTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		const auto input = _input->GetData();
		const auto inputSize = _input->GetSize();
		const auto output = _output->GetData();
		Exec([&]()
		{
			png_image image{};
			image.version = PNG_IMAGE_VERSION;
			if (png_image_begin_read_from_memory(&image, input, inputSize) == 0)
			{
				throw ElpidaException("Failed to read the PNG image: ", image.message);
			}
			image.format = PNG_FORMAT_RGB;
			if (png_image_finish_read(&image, nullptr, output, 0, nullptr) == 0)
			{
				throw ElpidaException("Failed to decode the PNG image: ", image.message);
			}
		});
	}

	TaskInfo DecodePngTask::DoGetInfo() const
	{
		return {
				"PNG decoding",
				"Decodes a PNG image to RGB pixels with libpng",
				"B",
				"The rate of decoding (PNG bytes)",
				ResultType::Throughput
		};
	}

	Size DecodePngTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> DecodePngTask::DoDuplicate() const
	{
		return std::make_unique<DecodePngTask>();
	}
} // Elpida::Benchmarks::Image
