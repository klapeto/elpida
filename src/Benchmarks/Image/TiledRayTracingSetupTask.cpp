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

#include "TiledRayTracingSetupTask.hpp"

#include "TiledRayTracingFrameData.hpp"

namespace Elpida::Benchmarks::Image
{
	TiledRayTracingSetupTask::TiledRayTracingSetupTask(std::size_t size, std::size_t samplesPerSide)
			:_size(size), _samplesPerSide(samplesPerSide)
	{
	}

	void TiledRayTracingSetupTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
	}

	void TiledRayTracingSetupTask::DoRun()
	{
		_outputData = std::make_shared<TiledRayTracingFrameData>(
				std::make_shared<TiledRayTracingFrame>(_size, _samplesPerSide),
				_inputData->GetAllocator());
	}

	SharedPtr<AbstractTaskData> TiledRayTracingSetupTask::Finalize()
	{
		_inputData.reset();
		return std::move(_outputData);
	}

	Size TiledRayTracingSetupTask::GetProcessedDataSize() const
	{
		return 0;
	}

	TaskInfo TiledRayTracingSetupTask::DoGetInfo() const
	{
		return {
				"Tiled ray tracing setup",
				"Builds the scene, the camera and the frame",
				"",
				"",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> TiledRayTracingSetupTask::DoDuplicate() const
	{
		return std::make_unique<TiledRayTracingSetupTask>(_size, _samplesPerSide);
	}
}
