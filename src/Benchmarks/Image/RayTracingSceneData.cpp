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

#include "RayTracingSceneData.hpp"

#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	void RayTracingScene::ConfigureForThreads(std::size_t threads)
	{
		auto newSize = minimumSize;
		while ((newSize / TileSize) * (newSize / TileSize) < MinimumTilesPerThread * threads)
		{
			newSize *= 2;
		}
		if (newSize == size && tiles) return;

		size = newSize;
		tilesPerRow = (size + TileSize - 1) / TileSize;
		frameBuffer = Graphics::FrameBuffer<Float>(size, size);
		tiles = std::make_unique<TileState[]>(GetTileCount());
		nextTile.store(0, std::memory_order_relaxed);
	}

	RayTracingSceneData::RayTracingSceneData(SharedPtr<RayTracingScene> scene, SharedPtr<Allocator> allocator)
			:_scene(std::move(scene)), _allocator(std::move(allocator))
	{
	}

	Vector<SharedPtr<AbstractTaskData>>
	RayTracingSceneData::Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		throw ElpidaException("The ray tracing job cannot be copied, only split");
	}

	Vector<SharedPtr<AbstractTaskData>>
	RayTracingSceneData::Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		_scene->ConfigureForThreads(targetAllocators.size());

		Vector<SharedPtr<AbstractTaskData>> returnVector;
		returnVector.reserve(targetAllocators.size());
		for (auto& allocator : targetAllocators)
		{
			returnVector.push_back(std::make_shared<RayTracingSceneData>(_scene, allocator));
		}
		return returnVector;
	}

	void RayTracingSceneData::Merge(const Vector<SharedPtr<AbstractTaskData>>& data)
	{
		// The chunks rendered into this job's framebuffer: nothing to gather.
	}
}
