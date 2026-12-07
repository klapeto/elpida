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

#include "TiledRayTracingRenderTask.hpp"

#include "TiledRayTracingFrameData.hpp"
#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	void TiledRayTracingRenderTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
		auto frameData = dynamic_cast<TiledRayTracingFrameData*>(_inputData.get());
		if (frameData == nullptr)
		{
			throw ElpidaException("Tiled ray tracing needs the frame from TiledRayTracingSetupTask as input");
		}
		_frame = &frameData->GetFrame();

		auto samples = _frame->GetSamplesPerSide();
		_raysPerTile = TiledRayTracingFrame::TileSize * TiledRayTracingFrame::TileSize * samples * samples;
	}

	void TiledRayTracingRenderTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			// BAD design. The frame should not have this logic
			_frame->RenderNextTile();
		});
	}

	Size TiledRayTracingRenderTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	SharedPtr<AbstractTaskData> TiledRayTracingRenderTask::Finalize()
	{
		_frame = nullptr;
		return std::move(_inputData);
	}

	Size TiledRayTracingRenderTask::GetProcessedDataSize() const
	{
		return _raysPerTile;
	}

	TaskInfo TiledRayTracingRenderTask::DoGetInfo() const
	{
		return {
				"Tiled 3D Ray Tracing",
				"Ray traces a 3D scene, all threads sharing the tiles of one frame",
				"Rays",
				"The ray tracing rate",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> TiledRayTracingRenderTask::DoDuplicate() const
	{
		return std::make_unique<TiledRayTracingRenderTask>();
	}
}
