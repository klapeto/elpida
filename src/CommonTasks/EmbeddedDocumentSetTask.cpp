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

#include "EmbeddedDocumentSetTask.hpp"
#include "DocumentSetTaskData.hpp"

#include <cstring>

namespace Elpida
{
	EmbeddedDocumentSetTask::EmbeddedDocumentSetTask(const unsigned char* data, const std::size_t* offsets,
			std::size_t count)
			: _data(data), _offsets(offsets), _count(count)
	{
	}

	void EmbeddedDocumentSetTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_outputData = std::make_shared<DocumentSetTaskData>(inputData->GetAllocator(), _offsets, _count);
		_outputData->Allocate(_offsets[_count]);
	}

	SharedPtr<AbstractTaskData> EmbeddedDocumentSetTask::Finalize()
	{
		return std::move(_outputData);
	}

	Size EmbeddedDocumentSetTask::GetProcessedDataSize() const
	{
		return _offsets[_count];
	}

	void EmbeddedDocumentSetTask::DoRun()
	{
		std::memcpy(_outputData->GetData(), _data, _offsets[_count]);
	}

	UniquePtr<Task> EmbeddedDocumentSetTask::DoDuplicate() const
	{
		return std::make_unique<EmbeddedDocumentSetTask>(_data, _offsets, _count);
	}

	TaskInfo EmbeddedDocumentSetTask::DoGetInfo() const
	{
		return {
				"Document loading",
				"Copies the built-in documents",
				"B",
				"How many bytes are copied",
				ResultType::Throughput
		};
	}
} // Elpida
