//  Copyright (c) 2025  Ioannis Panagiotopoulos
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <https://www.gnu.org/licenses/>.

//
// Created by klapeto on 7/4/2024.
//

#include "XmlParseBenchmark.hpp"

#include "ParseXmlDocumentSetTask.hpp"
#include "EmbeddedDocumentSetTask.hpp"
#include "EmbeddedDocuments.hpp"
#include "Elpida/Core/BenchmarkRunContext.hpp"

namespace Elpida::Benchmarks::Web
{

	Vector<TaskConfiguration> XmlParseBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> XmlParseBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		std::vector<std::unique_ptr<Task>> returnTasks;

		returnTasks.push_back(CreateTask<EmbeddedDocumentSetTask>(XmlDocuments, XmlDocuments_OFFSETS, XmlDocuments_COUNT));
		returnTasks.push_back(CreateTask<ParseXmlDocumentSetTask>());

		return returnTasks;
	}

	void XmlParseBenchmark::DoGetBenchmarkInfo(String& name, String& description,
			size_t& taskToUseAsScoreIndex, std::vector<TaskInfo>& taskInfos) const
	{
		name = "XML Parsing";
		description = "Parses real XML documents (bills of the US Congress) in turn to determine the parsing speed.";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentSetTask(XmlDocuments, XmlDocuments_OFFSETS, XmlDocuments_COUNT).GetInfo());
		taskInfos.push_back(ParseXmlDocumentSetTask().GetInfo());
	}

} // Elpida