/*
 *  Copyright (c) 2024-2025  Ioannis Panagiotopoulos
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

#include "RayTracingBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "RayTracingSceneSetupTask.hpp"
#include "RayTracingRenderTask.hpp"

namespace Elpida::Benchmarks::Image
{
	Vector<TaskConfiguration> RayTracingBenchmark::GetRequiredConfiguration() const
	{
		return {
			TaskConfiguration("Minimum render size", ConfigurationType::Integer, "256")
		};
	}

	Vector<UniquePtr<Task>> RayTracingBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		std::vector<std::unique_ptr<Task>> returnTasks;

		auto& configuration = context.GetConfiguration();

		returnTasks.push_back(CreateTask<RayTracingSceneSetupTask>(configuration.at(0).AsInteger()));
		returnTasks.push_back(CreateTask<RayTracingRenderTask>());

		return returnTasks;
	}

	void RayTracingBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "3D Ray Tracing";
		description = "Ray traces a 3D scene; with several threads, all threads share the tiles of one frame";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(RayTracingSceneSetupTask(0).GetInfo());
		taskInfos.push_back(RayTracingRenderTask().GetInfo());
	}
} // Elpida