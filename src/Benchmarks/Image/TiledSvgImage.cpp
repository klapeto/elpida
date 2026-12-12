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

#include "TiledSvgImage.hpp"

#include "Elpida/Core/ElpidaException.hpp"

#include <cmath>

namespace Elpida::Benchmarks::Image
{
	TiledSvgImage::TiledSvgImage(const SvgCalculatedDocument<SvgFloat>& document)
			:_tileBits(0), _interleaved(false), _nextTile(0)
	{
		auto& viewPort = document.GetViewPort();
		const auto width = static_cast<std::size_t>(std::ceil(viewPort.GetWidth()));
		const auto height = static_cast<std::size_t>(std::ceil(viewPort.GetHeight()));
		if (width == 0 || height == 0)
		{
			throw ElpidaException("Tiled Svg rasterization needs a document with a non-empty view port");
		}

		_backDrop = SvgBackDrop<SvgFloat>(width, height);
		_fragments = SvgDirectRasterizer<SvgFloat>::Fragment(document, _backDrop, TileSize, TileSize);
		_tiles = std::make_unique<TileState[]>(_fragments.size());

		const auto tilesPerRow = (width + TileSize - 1) / TileSize;
		const auto tilesPerColumn = (height + TileSize - 1) / TileSize;
		while ((std::size_t(1) << _tileBits) < tilesPerRow)
		{
			++_tileBits;
		}
		_interleaved = tilesPerRow == tilesPerColumn && (std::size_t(1) << _tileBits) == tilesPerRow
				&& tilesPerRow * tilesPerColumn == _fragments.size();
	}

	void TiledSvgImage::RasterizeNextTile(SvgDirectRasterizer<SvgFloat>& rasterizer,
			const SvgSuperSampler<SvgFloat>& superSampler)
	{
		const auto tileCount = GetTileCount();

		std::size_t tile;
		do
		{
			tile = GetTile(static_cast<std::size_t>(_nextTile.fetch_add(1, std::memory_order_relaxed) % tileCount));
		}
		while (_tiles[tile].busy.exchange(true, std::memory_order_acquire));	// skip tiles another thread rasterizes

		rasterizer.Rasterize(_fragments[tile], _backDrop, superSampler);

		_tiles[tile].busy.store(false, std::memory_order_release);
	}

	std::size_t TiledSvgImage::GetTile(std::size_t n) const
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
}
