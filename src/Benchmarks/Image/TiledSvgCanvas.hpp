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

#ifndef ELPIDA_TILEDSVGCANVAS_HPP
#define ELPIDA_TILEDSVGCANVAS_HPP

#include "Elpida/Svg/Rasterization/SvgBackDrop.hpp"
#include "Elpida/Svg/Rasterization/SvgDirectRasterizer.hpp"
#include "Elpida/Svg/Rasterization/SvgSuperSampler.hpp"
#include "Elpida/Core/UniquePtr.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace Elpida::Benchmarks::Image
{
	class TiledSvgImage;

	/**
	 * @brief What a group of threads writes while rasterizing a TiledSvgImage: the pixels, a busy flag per tile and the
	 * counter that hands out the tiles. The tiles themselves (the fragments) and their order stay in the image, shared
	 * by every group.
	 */
	class TiledSvgCanvas final
	{
	public:
		[[nodiscard]]
		SvgBackDrop<SvgFloat>& GetBackDrop()
		{
			return _backDrop;
		}

		/// Takes the next free tile of this canvas and rasterizes it
		void RasterizeNextTile(const TiledSvgImage& image, SvgDirectRasterizer<SvgFloat>& rasterizer,
				const SvgSuperSampler<SvgFloat>& superSampler);

		TiledSvgCanvas(std::size_t width, std::size_t height, std::size_t tileCount);
		TiledSvgCanvas(const TiledSvgCanvas&) = delete;
		TiledSvgCanvas(TiledSvgCanvas&&) = delete;
		TiledSvgCanvas& operator=(const TiledSvgCanvas&) = delete;
		TiledSvgCanvas& operator=(TiledSvgCanvas&&) = delete;
		~TiledSvgCanvas() = default;
	private:
		class alignas(64) TileState final	// own cache line: tiles next to each other are taken by different threads
		{
		public:
			/// Takes the tile if no other thread has it
			[[nodiscard]]
			bool TryTake()
			{
				return !_busy.exchange(true, std::memory_order_acquire);
			}

			void Release()
			{
				_busy.store(false, std::memory_order_release);
			}
		private:
			std::atomic<bool> _busy{ false };
		};

		SvgBackDrop<SvgFloat> _backDrop;
		UniquePtr<TileState[]> _tiles;
		alignas(64) std::atomic<std::uint64_t> _nextTile;	// own cache line: every thread of the group updates it
	};
}

#endif //ELPIDA_TILEDSVGCANVAS_HPP
