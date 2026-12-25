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

#include "TiledSvgCanvas.hpp"

#include "TiledSvgImage.hpp"

namespace Elpida::Benchmarks::Image
{
	TiledSvgCanvas::TiledSvgCanvas(std::size_t width, std::size_t height, std::size_t tileCount)
			:_backDrop(width, height), _tiles(std::make_unique<TileState[]>(tileCount)), _nextTile(0)
	{
	}

	void TiledSvgCanvas::RasterizeNextTile(const TiledSvgImage& image, SvgDirectRasterizer<SvgFloat>& rasterizer,
			const SvgSuperSampler<SvgFloat>& superSampler)
	{
		const auto tileCount = image.GetTileCount();

		std::size_t tile;
		do
		{
			tile = image.GetTile(static_cast<std::size_t>(_nextTile.fetch_add(1, std::memory_order_relaxed) % tileCount));
		}
		while (!_tiles[tile].TryTake());	// skip tiles another thread of the group rasterizes

		rasterizer.Rasterize(image.GetFragment(tile), _backDrop, superSampler);

		_tiles[tile].Release();
	}
}
