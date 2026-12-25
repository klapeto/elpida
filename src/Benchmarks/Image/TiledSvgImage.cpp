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
	TiledSvgImage::TiledSvgImage(const SvgCalculatedDocument<SvgFloat>& document, std::size_t tileSize)
			:_width(0), _height(0), _tileBits(0), _interleaved(false)
	{
		auto& viewPort = document.GetViewPort();
		_width = static_cast<std::size_t>(std::ceil(viewPort.GetWidth()));
		_height = static_cast<std::size_t>(std::ceil(viewPort.GetHeight()));
		if (_width == 0 || _height == 0)
		{
			throw ElpidaException("Tiled Svg rasterization needs a document with a non-empty view port");
		}
		if (tileSize == 0)
		{
			throw ElpidaException("Tiled Svg rasterization needs a tile size of at least 1");
		}

		{
			SvgBackDrop<SvgFloat> backDrop(_width, _height);	// Fragment takes its size only
			_fragments = SvgDirectRasterizer<SvgFloat>::Fragment(document, backDrop, tileSize, tileSize);
		}
		_canvases.push_back(std::make_unique<TiledSvgCanvas>(_width, _height, _fragments.size()));

		const auto tilesPerRow = (_width + tileSize - 1) / tileSize;
		const auto tilesPerColumn = (_height + tileSize - 1) / tileSize;
		while ((std::size_t(1) << _tileBits) < tilesPerRow)
		{
			++_tileBits;
		}
		_interleaved = tilesPerRow == tilesPerColumn && (std::size_t(1) << _tileBits) == tilesPerRow
				&& tilesPerRow * tilesPerColumn == _fragments.size();
	}

	void TiledSvgImage::EnsureCanvasCount(std::size_t count)
	{
		while (_canvases.size() < count)
		{
			_canvases.push_back(std::make_unique<TiledSvgCanvas>(_width, _height, _fragments.size()));
		}
	}
}
