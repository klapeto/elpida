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

#ifndef ELPIDA_TILEDSVGSETUPTASK_HPP
#define ELPIDA_TILEDSVGSETUPTASK_HPP

#include "Elpida/Core/Task.hpp"

namespace Elpida::Benchmarks::Image
{
	/**
	 * @brief Builds the shared image and its tiles from a calculated Svg document. Runs on one thread.
	 */
	class TiledSvgSetupTask final : public Task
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
			return ConcurrencyMode::None;
		}

		/// tileSize: the tiles' side in pixels; threadsPerImage: the most threads that share one canvas
		TiledSvgSetupTask(std::size_t tileSize, std::size_t threadsPerImage);
		~TiledSvgSetupTask() override = default;
	protected:
		void DoRun() override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _inputData;
		SharedPtr<AbstractTaskData> _outputData;
		std::size_t _tileSize;
		std::size_t _threadsPerImage;
	};
}

#endif //ELPIDA_TILEDSVGSETUPTASK_HPP
