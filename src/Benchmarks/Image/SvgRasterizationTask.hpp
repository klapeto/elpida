/*
 *  Copyright (c) 2025  Ioannis Panagiotopoulos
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

//
// Created by klapeto on 9/4/2024.
//

#ifndef ELPIDA_SVGRASTERIZATIONTASK_HPP
#define ELPIDA_SVGRASTERIZATIONTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include "../../../include/Elpida/Svg/Rasterization/SvgTiledRasterizer.hpp"

namespace Elpida
{
	class SvgRasterizationContext;
}

namespace Elpida::Benchmarks::Image
{
	class SvgRasterizationTask final : public MicroTask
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

		SvgRasterizationTask() = default;
		~SvgRasterizationTask() override = default;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _inputData;
		SvgRasterizationContext* _context = nullptr;
		//SvgTiledRasterizer::Scratch _scratch;
		Size _renderedArea = 0;
		Size _renderedBands = 0;
	};

} // Elpida

#endif //ELPIDA_SVGRASTERIZATIONTASK_HPP
