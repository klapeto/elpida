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

#include "SqliteBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentSetTask.hpp"
#include "SqliteTask.hpp"

namespace Elpida::Benchmarks::Database
{
	// The listing of the bills of the 119th US Congress (govinfo, public domain) and Pride and Prejudice (Project
	// Gutenberg, public domain), embedded at build time from Assets/SqliteDocuments
	extern const unsigned char SqliteDocuments[];
	extern const std::size_t SqliteDocuments_OFFSETS[];
	extern const std::size_t SqliteDocuments_COUNT;


	Vector<TaskConfiguration> SqliteBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> SqliteBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentSetTask>(SqliteDocuments, SqliteDocuments_OFFSETS, SqliteDocuments_COUNT));
		tasks.push_back(CreateTask<SqliteTask>());
		return tasks;
	}

	void SqliteBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "SQLite";
		description = "Runs an application workload (lookups, ranges, reports, full-text search, writes) on SQLite";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentSetTask(SqliteDocuments, SqliteDocuments_OFFSETS, SqliteDocuments_COUNT).GetInfo());
		taskInfos.push_back(SqliteTask().GetInfo());
	}
} // Elpida::Benchmarks::Database
