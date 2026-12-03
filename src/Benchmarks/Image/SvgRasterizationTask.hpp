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
#include "Elpida/Svg/SvgCalculatedDocument.hpp"
#include "Elpida/Svg/Rasterization/SvgBackDrop.hpp"
#include "Elpida/Svg/Rasterization/SvgDirectRasterizer.hpp"
#include "Elpida/Svg/Rasterization/SvgRenderFragment.hpp"
#include "Elpida/Svg/Rasterization/SvgSuperSampler.hpp"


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

		explicit SvgRasterizationTask(std::size_t subSamples);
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
		SvgSuperSampler<SvgFloat> _superSampler;
		SvgDirectRasterizer<SvgFloat> _rasterizer;
		SvgBackDrop<SvgFloat> _backDrop;	// this thread's own image
		SvgRenderFragment<SvgFloat> _fragment;
		std::size_t _pixelsPerImage = 0;
	};

} // Elpida

#endif //ELPIDA_SVGRASTERIZATIONTASK_HPP
