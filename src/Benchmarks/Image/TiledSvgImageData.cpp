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

#include "TiledSvgImageData.hpp"

#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	TiledSvgImageData::TiledSvgImageData(SharedPtr<TiledSvgImage> image,
			SharedPtr<Allocator> allocator, std::size_t threadsPerImage, std::size_t canvasIndex)
			:_image(std::move(image)), _threadsPerImage(threadsPerImage), _canvasIndex(canvasIndex),
			 _allocator(std::move(allocator))
	{
	}

	Vector<SharedPtr<AbstractTaskData>>
	TiledSvgImageData::Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		throw ElpidaException("The tiled Svg image cannot be copied, only split");
	}

	Vector<SharedPtr<AbstractTaskData>>
	TiledSvgImageData::Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		// One canvas per group of at most _threadsPerImage threads, the threads spread evenly over the groups
		const auto threads = targetAllocators.size();
		const auto groups = threads == 0 ? 1 : (threads + _threadsPerImage - 1) / _threadsPerImage;
		_image->EnsureCanvasCount(groups);

		Vector<SharedPtr<AbstractTaskData>> returnVector;
		returnVector.reserve(threads);
		for (std::size_t i = 0; i < threads; ++i)
		{
			returnVector.push_back(std::make_shared<TiledSvgImageData>(_image, targetAllocators[i], _threadsPerImage,
					i * groups / threads));
		}
		return returnVector;
	}

	void TiledSvgImageData::Merge(const Vector<SharedPtr<AbstractTaskData>>& data)
	{
		// every chunk rasterized into the same image: nothing to gather
	}
}
