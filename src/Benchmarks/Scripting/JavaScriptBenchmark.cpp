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

#include "JavaScriptBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentSetTask.hpp"
#include "RunJavaScriptTask.hpp"

namespace Elpida::Benchmarks::Scripting
{
	// marked and acorn (MIT) and five Markdown documents of Elpida, embedded at build time from
	// Assets/JavaScriptDocuments
	extern const unsigned char JavaScriptDocuments[];
	extern const std::size_t JavaScriptDocuments_OFFSETS[];
	extern const std::size_t JavaScriptDocuments_COUNT;


	Vector<TaskConfiguration> JavaScriptBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> JavaScriptBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentSetTask>(JavaScriptDocuments, JavaScriptDocuments_OFFSETS, JavaScriptDocuments_COUNT));
		tasks.push_back(CreateTask<RunJavaScriptTask>());
		return tasks;
	}

	void JavaScriptBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "JavaScript";
		description = "Renders Markdown documents to HTML (marked) and parses JavaScript (acorn) in the QuickJS engine";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentSetTask(JavaScriptDocuments, JavaScriptDocuments_OFFSETS, JavaScriptDocuments_COUNT).GetInfo());
		taskInfos.push_back(RunJavaScriptTask().GetInfo());
	}
} // Elpida::Benchmarks::Scripting
