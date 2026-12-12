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

#include "RouteFindingBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "RouteFindingTask.hpp"

namespace Elpida::Benchmarks::Math
{
	// The drivable roads of central Cambridge, UK (data (c) OpenStreetMap contributors, ODbL), embedded at build time
	// from Assets/
	extern const unsigned char RoadNetwork[];
	extern const std::size_t RoadNetwork_SIZE;


	Vector<TaskConfiguration> RouteFindingBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> RouteFindingBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(RoadNetwork, RoadNetwork_SIZE));
		tasks.push_back(CreateTask<RouteFindingTask>());
		return tasks;
	}

	void RouteFindingBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Route finding";
		description = "Finds shortest routes on the roads of Cambridge, UK with A*. Road data (c) OpenStreetMap contributors, ODbL (openstreetmap.org/copyright)";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentTask(RoadNetwork, RoadNetwork_SIZE).GetInfo());
		taskInfos.push_back(RouteFindingTask().GetInfo());
	}
} // Elpida::Benchmarks::Math
