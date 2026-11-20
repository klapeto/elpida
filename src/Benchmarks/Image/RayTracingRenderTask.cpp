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

#include "RayTracingRenderTask.hpp"

#include "RayTracingSceneData.hpp"
#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	void RayTracingRenderTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
		_sceneData = dynamic_cast<RayTracingSceneData*>(_inputData.get());
		if (_sceneData == nullptr)
		{
			throw ElpidaException("Ray tracing needs the scene from RayTracingSceneSetupTask as input");
		}
	}

	void RayTracingRenderTask::DoRunImpl()
	{
		auto& job = _sceneData->GetScene();
		const auto tileCount = job.GetTileCount();
		const auto tileSize = RayTracingScene::TileSize;

		Exec([&]()
		{
			// Take the next free tile. There are at least 16 tiles per thread, so a free one comes up within a few.
			std::size_t tile;
			do
			{
				tile = static_cast<std::size_t>(job.nextTile.fetch_add(1, std::memory_order_relaxed) % tileCount);
			} while (job.tiles[tile].busy.exchange(true, std::memory_order_acquire));

			auto x0 = (tile % job.tilesPerRow) * tileSize;
			auto y0 = (tile / job.tilesPerRow) * tileSize;
			job.camera.RenderTile(job.scene, job.frameBuffer, x0, y0, x0 + tileSize, y0 + tileSize);

			job.tiles[tile].busy.store(false, std::memory_order_release);	// back to the pool
		});
	}

	Size RayTracingRenderTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	SharedPtr<AbstractTaskData> RayTracingRenderTask::Finalize()
	{
		_sceneData = nullptr;
		return std::move(_inputData);
	}

	Size RayTracingRenderTask::GetProcessedDataSize() const
	{
		return RayTracingScene::TileSize * RayTracingScene::TileSize;	// rays per iteration (one tile)
	}

	TaskInfo RayTracingRenderTask::DoGetInfo() const
	{
		return {
				"3D Ray Tracing",
				"Ray traces a 3D scene, all threads sharing the tiles of one frame",
				"Rays",
				"The ray tracing rate",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> RayTracingRenderTask::DoDuplicate() const
	{
		return std::make_unique<RayTracingRenderTask>();
	}
}
