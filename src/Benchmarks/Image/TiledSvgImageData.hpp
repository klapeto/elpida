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

#ifndef ELPIDA_TILEDSVGIMAGEDATA_HPP
#define ELPIDA_TILEDSVGIMAGEDATA_HPP

#include "Elpida/Core/AbstractTaskData.hpp"
#include "TiledSvgImage.hpp"

namespace Elpida::Benchmarks::Image
{
	/**
	 * @brief Task data that holds the image. Split gives every thread a chunk that refers to the same image, so the
	 * threads share its tiles (ConcurrencyMode::ChunkInput).
	 */
	class TiledSvgImageData final : public AbstractTaskData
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
		TiledSvgImage& GetImage() const
		{
			return *_image;
		}

		/// The canvas of the image this chunk's thread rasterizes into
		[[nodiscard]]
		TiledSvgCanvas& GetCanvas() const
		{
			return _image->GetCanvas(_canvasIndex);
		}

		TiledSvgImageData(SharedPtr<TiledSvgImage> image, SharedPtr<Allocator> allocator, std::size_t threadsPerImage,
				std::size_t canvasIndex = 0);
		~TiledSvgImageData() override = default;
	private:
		SharedPtr<TiledSvgImage> _image;
		std::size_t _threadsPerImage;
		std::size_t _canvasIndex;
		SharedPtr<Allocator> _allocator;
	};
}

#endif //ELPIDA_TILEDSVGIMAGEDATA_HPP
