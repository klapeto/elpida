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

#include "ParseXmlDocumentSetTask.hpp"

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/SimpleTaskData.hpp"
#include "Elpida/Xml/XmlParser.hpp"

namespace Elpida
{
	TaskInfo ParseXmlDocumentSetTask::DoGetInfo() const
	{
		return { "XML Parsing",
				 "Parses XML documents in turn and measures the parsing throughput",
				 "chars",
				 "How many characters are processes in the time",
				 ResultType::Throughput };
	}

	UniquePtr<Task> ParseXmlDocumentSetTask::DoDuplicate() const
	{
		return std::make_unique<ParseXmlDocumentSetTask>();
	}

	void ParseXmlDocumentSetTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_documents = std::dynamic_pointer_cast<DocumentSetTaskData>(std::move(inputData));
		if (_documents == nullptr)
		{
			throw ElpidaException("ParseXmlDocumentSetTask requires a DocumentSetTaskData input");
		}
	}

	SharedPtr<AbstractTaskData> ParseXmlDocumentSetTask::Finalize()
	{
		return std::make_shared<SimpleTaskData<XmlElement>>(std::move(_parsedElement), _documents->GetAllocator());
	}

	Size ParseXmlDocumentSetTask::GetProcessedDataSize() const
	{
		return _documents->GetAverageDocumentSize();
	}

	void ParseXmlDocumentSetTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		auto& documents = *_documents;
		const auto count = documents.GetDocumentCount();
		std::size_t next = 0;

		Exec([&]()
		{
			// Release the previous result first, so only one parsed document is alive (keeps the footprint in cache)
			_parsedElement = XmlElement();
			_parsedElement = XmlParser::Parse(documents.GetDocument(next), documents.GetDocumentSize(next));
			next = next + 1 == count ? 0 : next + 1;
		});
	}

	Size ParseXmlDocumentSetTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}
} // Elpida
