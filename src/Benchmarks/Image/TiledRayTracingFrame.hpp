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

#ifndef ELPIDA_TILEDRAYTRACINGFRAME_HPP
#define ELPIDA_TILEDRAYTRACINGFRAME_HPP

#include "Elpida/Core/Float.hpp"
#include "Elpida/Graphics/Camera.hpp"
#include "Elpida/Graphics/FrameBuffer.hpp"
#include "Elpida/Graphics/Scene.hpp"
#include "Elpida/Core/UniquePtr.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace Elpida::Benchmarks::Image
{
	/**
	 * @brief One frame that all threads render together, tile by tile.
	 *
	 * The frame has a fixed size for any number of threads. A tile is TileSize x TileSize pixels spread over the whole
	 * frame: tile (column, row) is the pixels (column + i * tilesPerRow, row + j * tilesPerRow). Every tile so samples
	 * the whole picture and costs about the same. Tiles are handed out round after round from a shared counter, in an
	 * order that spreads every part of a round evenly over the frame, so a run that renders only part of a round
	 * renders a fair sample. A tile is rendered by one thread at a time.
	 */
	class TiledRayTracingFrame
	{
	public:
		static constexpr std::size_t TileSize = 16;

		[[nodiscard]]
		std::size_t GetSize() const
		{
			return _size;
		}

		[[nodiscard]]
		std::size_t GetSamplesPerSide() const
		{
			return _samplesPerSide;
		}

		[[nodiscard]]
		std::size_t GetTileCount() const
		{
			return _tilesPerRow * _tilesPerRow;
		}

		void RenderNextTile();

		TiledRayTracingFrame(std::size_t size, std::size_t samplesPerSide);
		~TiledRayTracingFrame() = default;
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

		Graphics::Scene<Float> _scene;
		Graphics::Camera<Float> _camera;
		Graphics::FrameBuffer<Float> _frameBuffer;
		UniquePtr<TileState[]> _tiles;
		std::size_t _size;
		std::size_t _tilesPerRow;
		std::size_t _tileBits;
		std::size_t _samplesPerSide;
		alignas(64) std::atomic<std::uint64_t> _nextTile;	// own cache line: every thread updates it

		void GetTile(std::size_t n, std::size_t& column, std::size_t& row) const;
	};
}

#endif //ELPIDA_TILEDRAYTRACINGFRAME_HPP
