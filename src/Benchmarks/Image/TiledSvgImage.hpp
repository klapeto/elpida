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

#ifndef ELPIDA_TILEDSVGIMAGE_HPP
#define ELPIDA_TILEDSVGIMAGE_HPP

#include "Elpida/Svg/SvgCalculatedDocument.hpp"
#include "Elpida/Svg/Rasterization/SvgRenderFragment.hpp"
#include "TiledSvgCanvas.hpp"
#include "Elpida/Core/Vector.hpp"
#include "Elpida/Core/UniquePtr.hpp"

#include <cstddef>

namespace Elpida::Benchmarks::Image
{
	/**
	 * @brief One SVG image that threads rasterize together, tile by tile.
	 *
	 * The image and its tiles (tileSize x tileSize pixels, SvgDirectRasterizer::Fragment) are fixed for any number of
	 * threads. Tiles are handed out round after round from a counter. When the tiles form a square power-of-two grid
	 * the order spreads every part of a round evenly over the image (as TiledRayTracingFrame), otherwise it is row by
	 * row. A tile is rasterized by one thread at a time; rasterizing a tile clears it first, so every round gives the
	 * same image.
	 *
	 * The pixels, the tiles' busy flags and the counter are in a TiledSvgCanvas. Every group of threads (at most
	 * "threads per image" threads) has its own canvas of the same image: on a machine with many threads, a group
	 * neither runs out of free tiles nor shares its counter with more threads than that. A machine with up to that
	 * many threads has one canvas, as before.
	 */
	class TiledSvgImage final
	{
	public:
		[[nodiscard]]
		std::size_t GetTileCount() const
		{
			return _fragments.size();
		}

		[[nodiscard]]
		std::size_t GetPixelCount() const
		{
			return _width * _height;
		}

		[[nodiscard]]
		const SvgRenderFragment<SvgFloat>& GetFragment(std::size_t tile) const
		{
			return _fragments[tile];
		}

		/// The tile that the n-th tile of a round is
		[[nodiscard]]
		std::size_t GetTile(std::size_t n) const
		{
			if (!_interleaved)
			{
				return n;
			}

			// The even and odd bits of n, each reversed, give the column and the row (as TiledRayTracingFrame::GetTile).
			// The fragments are row by row.
			std::size_t column = 0;
			std::size_t row = 0;
			for (std::size_t bit = 0; bit < _tileBits; ++bit)
			{
				column |= ((n >> (2 * bit)) & 1) << (_tileBits - 1 - bit);
				row |= ((n >> (2 * bit + 1)) & 1) << (_tileBits - 1 - bit);
			}
			return (row << _tileBits) + column;
		}

		[[nodiscard]]
		std::size_t GetCanvasCount() const
		{
			return _canvases.size();
		}

		[[nodiscard]]
		TiledSvgCanvas& GetCanvas(std::size_t index)
		{
			return *_canvases[index];
		}

		/// Adds canvases until there are count; never removes any
		void EnsureCanvasCount(std::size_t count);

		TiledSvgImage(const SvgCalculatedDocument<SvgFloat>& document, std::size_t tileSize);
		TiledSvgImage(const TiledSvgImage&) = delete;
		TiledSvgImage(TiledSvgImage&&) = delete;
		TiledSvgImage& operator=(const TiledSvgImage&) = delete;
		TiledSvgImage& operator=(TiledSvgImage&&) = delete;
		~TiledSvgImage() = default;
	private:
		Vector<SvgRenderFragment<SvgFloat>> _fragments;
		Vector<UniquePtr<TiledSvgCanvas>> _canvases;
		std::size_t _width;
		std::size_t _height;
		std::size_t _tileBits;	// tiles per row = 1 << _tileBits when interleaved
		bool _interleaved;
	};
}

#endif //ELPIDA_TILEDSVGIMAGE_HPP
