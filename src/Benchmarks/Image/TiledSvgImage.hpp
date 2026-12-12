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
#include "Elpida/Svg/Rasterization/SvgBackDrop.hpp"
#include "Elpida/Svg/Rasterization/SvgDirectRasterizer.hpp"
#include "Elpida/Svg/Rasterization/SvgRenderFragment.hpp"
#include "Elpida/Svg/Rasterization/SvgSuperSampler.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace Elpida::Benchmarks::Image
{
	/**
	 * @brief One SVG image that all threads rasterize together, tile by tile.
	 *
	 * The image and its tiles (TileSize x TileSize pixels, SvgDirectRasterizer::Fragment) are fixed for any number of
	 * threads. Tiles are handed out round after round from a shared counter. When the tiles form a square power-of-two
	 * grid the order spreads every part of a round evenly over the image (as TiledRayTracingFrame), otherwise it is row
	 * by row. A tile is rasterized by one thread at a time; rasterizing a tile clears it first, so every round gives the
	 * same image.
	 */
	class TiledSvgImage
	{
	public:
		static constexpr std::size_t TileSize = 16;

		[[nodiscard]]
		std::size_t GetTileCount() const
		{
			return _fragments.size();
		}

		[[nodiscard]]
		std::size_t GetPixelCount() const
		{
			return _backDrop.GetWidth() * _backDrop.GetHeight();
		}

		[[nodiscard]]
		SvgBackDrop<SvgFloat>& GetBackDrop()
		{
			return _backDrop;
		}

		void RasterizeNextTile(SvgDirectRasterizer<SvgFloat>& rasterizer, const SvgSuperSampler<SvgFloat>& superSampler);

		explicit TiledSvgImage(const SvgCalculatedDocument<SvgFloat>& document);
		~TiledSvgImage() = default;
	private:
		struct alignas(64) TileState	// own cache line: tiles next to each other are taken by different threads
		{
			std::atomic<bool> busy{ false };
		};

		SvgBackDrop<SvgFloat> _backDrop;
		std::vector<SvgRenderFragment<SvgFloat>> _fragments;
		std::unique_ptr<TileState[]> _tiles;
		std::size_t _tileBits;	// tiles per row = 1 << _tileBits when interleaved
		bool _interleaved;
		alignas(64) std::atomic<std::uint64_t> _nextTile;	// own cache line: every thread updates it

		[[nodiscard]]
		std::size_t GetTile(std::size_t n) const;
	};
}

#endif //ELPIDA_TILEDSVGIMAGE_HPP
