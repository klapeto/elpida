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

#include "TiledRayTracingFrameData.hpp"

#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	TiledRayTracingFrameData::TiledRayTracingFrameData(SharedPtr<TiledRayTracingFrame> frame,
			SharedPtr<Allocator> allocator)
			:_frame(std::move(frame)), _allocator(std::move(allocator))
	{
	}

	Vector<SharedPtr<AbstractTaskData>>
	TiledRayTracingFrameData::Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		throw ElpidaException("The tiled ray tracing frame cannot be copied, only split");
	}

	Vector<SharedPtr<AbstractTaskData>>
	TiledRayTracingFrameData::Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		Vector<SharedPtr<AbstractTaskData>> returnVector;
		returnVector.reserve(targetAllocators.size());
		for (auto& allocator : targetAllocators)
		{
			returnVector.push_back(std::make_shared<TiledRayTracingFrameData>(_frame, allocator));
		}
		return returnVector;
	}

	void TiledRayTracingFrameData::Merge(const Vector<SharedPtr<AbstractTaskData>>& data)
	{
		// every chunk rendered into the same frame: nothing to gather
	}
}
