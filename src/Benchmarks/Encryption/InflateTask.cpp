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

#include "InflateTask.hpp"

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/RawTaskData.hpp"

#include <zlib.h>

#include <cstring>
#include <vector>

namespace Elpida::Benchmarks::Encryption
{
	void InflateTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
	}

	SharedPtr<AbstractTaskData> InflateTask::Finalize()
	{
		_input.reset();
		return std::move(_output);
	}

	Size InflateTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void InflateTask::DoRun()
	{
		z_stream stream{};
		if (inflateInit(&stream) != Z_OK)
		{
			throw ElpidaException("Failed to initialize zlib inflate");
		}

		std::vector<unsigned char> result;
		unsigned char buffer[65536];
		stream.next_in = _input->GetData();
		stream.avail_in = static_cast<uInt>(_input->GetSize());
		int status;
		do
		{
			stream.next_out = buffer;
			stream.avail_out = sizeof(buffer);
			status = inflate(&stream, Z_NO_FLUSH);
			if (status != Z_OK && status != Z_STREAM_END)
			{
				inflateEnd(&stream);
				throw ElpidaException("Failed to decompress the archive");
			}
			result.insert(result.end(), buffer, buffer + (sizeof(buffer) - stream.avail_out));
		}
		while (status != Z_STREAM_END);
		inflateEnd(&stream);

		_output = std::make_shared<RawTaskData>(_input->GetAllocator());
		_output->Allocate(result.size());
		std::memcpy(_output->GetData(), result.data(), result.size());
	}

	TaskInfo InflateTask::DoGetInfo() const
	{
		return {
				"Archive extraction",
				"Decompresses the built-in archive of real files",
				"B",
				"The rate of decompression",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> InflateTask::DoDuplicate() const
	{
		return std::make_unique<InflateTask>();
	}
} // Elpida::Benchmarks::Encryption
