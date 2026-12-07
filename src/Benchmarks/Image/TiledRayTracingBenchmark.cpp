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

#include "TiledRayTracingBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "TiledRayTracingSetupTask.hpp"
#include "TiledRayTracingRenderTask.hpp"

namespace Elpida::Benchmarks::Image
{
	Vector<TaskConfiguration> TiledRayTracingBenchmark::GetRequiredConfiguration() const
	{
		return {
			TaskConfiguration("Render size", ConfigurationType::Integer, "1024"),
			TaskConfiguration("Samples per pixel side", ConfigurationType::Integer, "6")
		};
	}

	Vector<UniquePtr<Task>> TiledRayTracingBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		std::vector<std::unique_ptr<Task>> returnTasks;

		auto& configuration = context.GetConfiguration();

		returnTasks.push_back(CreateTask<TiledRayTracingSetupTask>(configuration.at(0).AsInteger(),
				configuration.at(1).AsInteger()));
		returnTasks.push_back(CreateTask<TiledRayTracingRenderTask>());

		return returnTasks;
	}

	void TiledRayTracingBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Tiled 3D Ray Tracing";
		description = "Ray traces a 3D scene, all threads sharing the tiles of one frame";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(TiledRayTracingSetupTask(0, 1).GetInfo());
		taskInfos.push_back(TiledRayTracingRenderTask().GetInfo());
	}
} // Elpida
