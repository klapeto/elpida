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

#ifndef ELPIDA_TILEDRAYTRACINGFRAMEDATA_HPP
#define ELPIDA_TILEDRAYTRACINGFRAMEDATA_HPP

#include "Elpida/Core/AbstractTaskData.hpp"
#include "TiledRayTracingFrame.hpp"

namespace Elpida::Benchmarks::Image
{
	/**
	 * @brief Task data that holds the frame. Split gives every thread a chunk that refers to the same frame, so the
	 * threads share its tiles (ConcurrencyMode::ChunkInput).
	 */
	class TiledRayTracingFrameData final : public AbstractTaskData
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
		TiledRayTracingFrame& GetFrame() const
		{
			return *_frame;
		}

		TiledRayTracingFrameData(SharedPtr<TiledRayTracingFrame> frame, SharedPtr<Allocator> allocator);
		~TiledRayTracingFrameData() override = default;
	private:
		SharedPtr<TiledRayTracingFrame> _frame;
		SharedPtr<Allocator> _allocator;
	};
}

#endif //ELPIDA_TILEDRAYTRACINGFRAMEDATA_HPP
