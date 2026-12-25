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

#ifndef ELPIDA_TILEDSVGRASTERIZATIONTASK_HPP
#define ELPIDA_TILEDSVGRASTERIZATIONTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Svg/Rasterization/SvgDirectRasterizer.hpp"
#include "Elpida/Svg/Rasterization/SvgSuperSampler.hpp"

namespace Elpida::Benchmarks::Image
{
	class TiledSvgImage;
	class TiledSvgCanvas;

	/**
	 * @brief Rasterizes the image one tile per iteration. With several threads (ConcurrencyMode::ChunkInput) all
	 * threads share the tiles of the one image: faster threads rasterize more tiles.
	 */
	class TiledSvgRasterizationTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		[[nodiscard]]
		ConcurrencyMode GetAllowedConcurrency() const override
		{
			return ConcurrencyMode::ChunkInput;
		}

		explicit TiledSvgRasterizationTask(std::size_t subSamples);
		~TiledSvgRasterizationTask() override = default;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _inputData;
		SvgSuperSampler<SvgFloat> _superSampler;
		SvgDirectRasterizer<SvgFloat> _rasterizer;	// this thread's own
		TiledSvgImage* _image = nullptr;
		TiledSvgCanvas* _canvas = nullptr;	// this thread's group's
		Size _pixelsPerTile = 0;
	};
}

#endif //ELPIDA_TILEDSVGRASTERIZATIONTASK_HPP
