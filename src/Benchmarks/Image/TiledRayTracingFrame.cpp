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

#include "TiledRayTracingFrame.hpp"

#include "SceneCreator.hpp"

namespace Elpida::Benchmarks::Image
{
	using namespace Elpida::Graphics;

	TiledRayTracingFrame::TiledRayTracingFrame(std::size_t size, std::size_t samplesPerSide)
			:_tileBits(0), _samplesPerSide(samplesPerSide < 1 ? 1 : samplesPerSide), _nextTile(0)
	{
		// a power-of-two number of tiles per row, at least one
		while ((TileSize << _tileBits) < size)
		{
			++_tileBits;
		}
		_tilesPerRow = std::size_t(1) << _tileBits;
		_size = _tilesPerRow * TileSize;

		_scene = SceneCreator::GenerateScene<Float>();
		_camera = Camera<Float>({ -40.0, 40.0, 40.0 }, { 0.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 });
		_frameBuffer = FrameBuffer<Float>(_size, _size);
		_tiles = std::make_unique<TileState[]>(GetTileCount());
	}

	void TiledRayTracingFrame::RenderNextTile()
	{
		const auto tileCount = GetTileCount();

		std::size_t tile, column, row;
		do
		{
			GetTile(static_cast<std::size_t>(_nextTile.fetch_add(1, std::memory_order_relaxed) % tileCount), column, row);
			tile = row * _tilesPerRow + column;
		}
		while (_tiles[tile].busy.exchange(true, std::memory_order_acquire));	// skip tiles another thread renders

		_camera.RenderInterleaved(_scene, _frameBuffer, column, row, _tilesPerRow, TileSize, _samplesPerSide);

		_tiles[tile].busy.store(false, std::memory_order_release);
	}

	void TiledRayTracingFrame::GetTile(std::size_t n, std::size_t& column, std::size_t& row) const
	{
		// The even and odd bits of n, each reversed, give the column and the row: the first four tiles of a round are
		// the corners of the four quadrants, the next twelve fill the sixteenths and so on.
		column = 0;
		row = 0;
		for (std::size_t bit = 0; bit < _tileBits; ++bit)
		{
			column |= ((n >> (2 * bit)) & 1) << (_tileBits - 1 - bit);
			row |= ((n >> (2 * bit + 1)) & 1) << (_tileBits - 1 - bit);
		}
	}
}
