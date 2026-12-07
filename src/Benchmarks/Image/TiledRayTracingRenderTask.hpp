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

#ifndef ELPIDA_TILEDRAYTRACINGRENDERTASK_HPP
#define ELPIDA_TILEDRAYTRACINGRENDERTASK_HPP

#include "Elpida/Core/MicroTask.hpp"

namespace Elpida::Benchmarks::Image
{
	class TiledRayTracingFrame;

	/**
	 * @brief Renders the frame one tile per iteration. With several threads (ConcurrencyMode::ChunkInput) all threads
	 * share the tiles of the one frame: faster threads render more tiles.
	 */
	class TiledRayTracingRenderTask final : public MicroTask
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

		TiledRayTracingRenderTask() = default;
		~TiledRayTracingRenderTask() override = default;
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
		TiledRayTracingFrame* _frame = nullptr;
		Size _raysPerTile = 0;
	};
}

#endif //ELPIDA_TILEDRAYTRACINGRENDERTASK_HPP
