//  Copyright (c) 2024-2025  Ioannis Panagiotopoulos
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

#include "RegexBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "EmbeddedDocuments.hpp"
#include "RegexTask.hpp"

namespace Elpida::Benchmarks::Web
{
	Vector<TaskConfiguration> RegexBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> RegexBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		std::vector<std::unique_ptr<Task>> returnTasks;

		returnTasks.push_back(CreateTask<EmbeddedDocumentTask>(RegexBenchmarkText, RegexBenchmarkText_SIZE));
		returnTasks.push_back(CreateTask<RegexTask>());

		return returnTasks;
	}

	void RegexBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Regex (Boost)";
		description = "Searches text with regex";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentTask(RegexBenchmarkText, RegexBenchmarkText_SIZE).GetInfo());
		taskInfos.push_back(RegexTask().GetInfo());
	}
} // Elpida