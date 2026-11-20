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

#include "RayTracingSceneSetupTask.hpp"

#include "RayTracingSceneData.hpp"
#include "SceneCreator.hpp"

#include <algorithm>

namespace Elpida::Benchmarks::Image
{
	using namespace Elpida::Graphics;

	RayTracingSceneSetupTask::RayTracingSceneSetupTask(std::size_t minimumSize)
			:_minimumSize(minimumSize)
	{
	}

	void RayTracingSceneSetupTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
	}

	void RayTracingSceneSetupTask::DoRun()
	{
		auto scene = std::make_shared<RayTracingScene>();
		scene->scene = SceneCreator::GenerateScene<Float>();
		scene->camera = Camera<Float>({ -40.0, 40.0, 40.0 }, { 0.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 });

		// whole tiles, at least one
		auto tiles = std::max<std::size_t>(1, (_minimumSize + RayTracingScene::TileSize - 1) / RayTracingScene::TileSize);
		scene->minimumSize = tiles * RayTracingScene::TileSize;
		scene->ConfigureForThreads(1);	// Split resizes it for more threads

		_outputData = std::make_shared<RayTracingSceneData>(std::move(scene), _inputData->GetAllocator());
	}

	SharedPtr<AbstractTaskData> RayTracingSceneSetupTask::Finalize()
	{
		_inputData.reset();
		return std::move(_outputData);
	}

	Size RayTracingSceneSetupTask::GetProcessedDataSize() const
	{
		return 0;
	}

	TaskInfo RayTracingSceneSetupTask::DoGetInfo() const
	{
		return {
				"Ray tracing scene setup",
				"Builds the scene, the camera and the framebuffer",
				"",
				"",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> RayTracingSceneSetupTask::DoDuplicate() const
	{
		return std::make_unique<RayTracingSceneSetupTask>(_minimumSize);
	}
}
