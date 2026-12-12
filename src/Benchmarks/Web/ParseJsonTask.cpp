/*
 *  Copyright (c) 2025  Ioannis Panagiotopoulos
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

//
// Created by klapeto on 7/4/2024.
//

#include "ParseJsonTask.hpp"
#include "Elpida/Core/SimpleTaskData.hpp"
#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Web
{
	void ParseJsonTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_documents = std::dynamic_pointer_cast<DocumentSetTaskData>(std::move(inputData));
		if (_documents == nullptr)
		{
			throw ElpidaException("ParseJsonTask requires a DocumentSetTaskData input");
		}
	}

	SharedPtr<AbstractTaskData> ParseJsonTask::Finalize()
	{
		return std::make_shared<SimpleTaskData<nlohmann::json>>(std::move(_parsedElement), _documents->GetAllocator());
	}

	TaskInfo ParseJsonTask::DoGetInfo() const
	{
		return { "JSON Parsing",
				 "Parses JSON documents in turn and measures the parsing throughput",
				 "chars",
				 "How many characters are processes in the time",
				 ResultType::Throughput
		};
	}

	Size ParseJsonTask::GetProcessedDataSize() const
	{
		return _documents->GetAverageDocumentSize();
	}

	void ParseJsonTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		auto& documents = *_documents;
		const auto count = documents.GetDocumentCount();
		std::size_t next = 0;

		Exec([&]()
		{
			// Release the previous result first, so only one parsed document is alive (keeps the footprint in cache)
			_parsedElement = nullptr;
			_parsedElement = nlohmann::json::parse(
					std::string_view{ documents.GetDocument(next), documents.GetDocumentSize(next) });
			next = next + 1 == count ? 0 : next + 1;
		});
	}

	Size ParseJsonTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> ParseJsonTask::DoDuplicate() const
	{
		return std::make_unique<ParseJsonTask>();
	}
} // Elpida