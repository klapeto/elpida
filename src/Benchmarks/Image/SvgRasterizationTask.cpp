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

#include "SvgRasterizationTask.hpp"

#include "SvgRasterizationContext.hpp"
#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	void SvgRasterizationTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
		_context = dynamic_cast<SvgRasterizationContext*>(_inputData.get());
		if (_context == nullptr)
		{
			throw ElpidaException("Svg rasterization needs the job from SvgRasterizationSetupTask as input");
		}
		_renderedArea = 0;
		_renderedBands = 0;
	}

	void SvgRasterizationTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			// // There are at least two bands per thread, so a free one comes up within a few.
			// auto fragment = _context->;
			//
			// job.rasterizer.RenderBand((int)band, job.output.data(), _scratch);
			// _renderedArea += job.bandAreas[band];
			// _renderedBands++;
			//
			// job.bands.Release(band);	// back to the queue
		});
	}

	SharedPtr<AbstractTaskData> SvgRasterizationTask::Finalize()
	{
		//_sceneData = nullptr;
		return std::move(_inputData);
	}

	// Bands differ in cost, so an iteration counts the pixels of the bands this thread actually rendered, on average
	Size SvgRasterizationTask::GetProcessedDataSize() const
	{
		return _renderedBands > 0 ? (_renderedArea + _renderedBands / 2) / _renderedBands : 0;
	}

	TaskInfo SvgRasterizationTask::DoGetInfo() const
	{
		return { "Svg Rasterization",
				 "Rasterizes a calculated Svg document, all threads sharing the bands of one image",
				 "pixels",
				 "How many pixels per second are calculated on average",
				 ResultType::Throughput
		};
	}

	Size SvgRasterizationTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> SvgRasterizationTask::DoDuplicate() const
	{
		return std::make_unique<SvgRasterizationTask>();
	}
} // Elpida
