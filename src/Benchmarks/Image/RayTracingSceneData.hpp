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

#ifndef ELPIDA_RAYTRACINGSCENEDATA_HPP
#define ELPIDA_RAYTRACINGSCENEDATA_HPP

#include "Elpida/Core/AbstractTaskData.hpp"
#include "Elpida/Core/Float.hpp"
#include "Elpida/Graphics/Camera.hpp"
#include "Elpida/Graphics/FrameBuffer.hpp"
#include "Elpida/Graphics/Scene.hpp"

#include <atomic>
#include <cstdint>
#include <memory>

namespace Elpida::Benchmarks::Image
{
	// The ray tracing job: one scene and camera, one framebuffer split into 16x16 tiles, and the state the threads use
	// to share the tiles: a counter that hands out tiles in order, round after round, and a busy flag per tile so a
	// tile is rendered by one thread at a time (a tile goes back to the pool when its thread is done with it).
	struct RayTracingScene
	{
		static constexpr std::size_t TileSize = 16;
		static constexpr std::size_t MinimumTilesPerThread = 16;

		struct alignas(64) TileState	// own cache line: tiles next to each other are taken by different threads
		{
			std::atomic<bool> busy{ false };
		};

		Graphics::Scene<Float> scene;
		Graphics::Camera<Float> camera;
		Graphics::FrameBuffer<Float> frameBuffer;
		std::unique_ptr<TileState[]> tiles;
		std::size_t minimumSize = 0;
		std::size_t size = 0;
		std::size_t tilesPerRow = 0;

		alignas(64) std::atomic<std::uint64_t> nextTile{ 0 };	// own cache line: every thread updates it

		// Sizes the frame for the threads that render it: the smallest power-of-two multiple of the minimum size with
		// at least MinimumTilesPerThread tiles per thread. Every size shows the same picture, at a higher resolution.
		void ConfigureForThreads(std::size_t threads);

		[[nodiscard]]
		std::size_t GetTileCount() const
		{
			return tilesPerRow * tilesPerRow;
		}
	};

	// Task data for the ray tracing job. Split sizes the frame for the number of threads and gives every thread a chunk
	// that shares the same job: the threads then divide the tiles between them at run time (RayTracingRenderTask).
	class RayTracingSceneData final : public AbstractTaskData
	{
	public:
		[[nodiscard]]
		unsigned char* GetData() const override
		{
			return nullptr;
		}

		[[nodiscard]]
		Size GetSize() const override
		{
			return 0;
		}

		void Allocate(Size size) override
		{
		}

		void ReAllocate(Size size) override
		{
		}

		void Deallocate() override
		{
		}

		[[nodiscard]]
		SharedPtr<Allocator> GetAllocator() const override
		{
			return _allocator;
		}

		[[nodiscard]]
		Vector<SharedPtr<AbstractTaskData>> Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const override;

		[[nodiscard]]
		Vector<SharedPtr<AbstractTaskData>> Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const override;

		void Merge(const Vector<SharedPtr<AbstractTaskData>>& data) override;

		[[nodiscard]]
		RayTracingScene& GetScene() const
		{
			return *_scene;
		}

		RayTracingSceneData(SharedPtr<RayTracingScene> scene, SharedPtr<Allocator> allocator);
		~RayTracingSceneData() override = default;
	private:
		SharedPtr<RayTracingScene> _scene;
		SharedPtr<Allocator> _allocator;
	};
}

#endif //ELPIDA_RAYTRACINGSCENEDATA_HPP
