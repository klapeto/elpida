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

#include "ParallelZlibCompressionBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "GenerateLoremIpsum.hpp"
#include "ParallelZlibCompressionTask.hpp"

namespace Elpida::Benchmarks::Compression
{
	Vector<TaskConfiguration> ParallelZlibCompressionBenchmark::GetRequiredConfiguration() const
	{
		return {
				TaskConfiguration("Data size", ConfigurationType::Integer, "1048576"),
				TaskConfiguration("Block size", ConfigurationType::Integer, "65536"),
				TaskConfiguration("Compression level", ConfigurationType::Integer, "6")
		};
	}

	Vector<UniquePtr<Task>> ParallelZlibCompressionBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		auto& configuration = context.GetConfiguration();

		tasks.push_back(CreateTask<GenerateLoremIpsum>(configuration.at(0).AsInteger()));
		tasks.push_back(CreateTask<ParallelZlibCompressionTask>(configuration.at(1).AsInteger(),
				static_cast<int>(configuration.at(2).AsInteger())));
		return tasks;
	}

	void ParallelZlibCompressionBenchmark::DoGetBenchmarkInfo(String& name, String& description,
			size_t& taskToUseAsScoreIndex, std::vector<TaskInfo>& taskInfos) const
	{
		name = "Parallel zlib compression";
		description = "Compresses one input in blocks with zlib, all threads sharing the blocks";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(GenerateLoremIpsum(56).GetInfo());
		taskInfos.push_back(ParallelZlibCompressionTask(65536, 6).GetInfo());
	}
}
