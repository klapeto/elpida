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

#include "TiledSvgRasterizationTask.hpp"

#include "TiledSvgImageData.hpp"
#include "Elpida/Core/ElpidaException.hpp"

namespace Elpida::Benchmarks::Image
{
	TiledSvgRasterizationTask::TiledSvgRasterizationTask(std::size_t subSamples)
			:_superSampler(subSamples)
	{
	}

	void TiledSvgRasterizationTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
		auto imageData = dynamic_cast<TiledSvgImageData*>(_inputData.get());
		if (imageData == nullptr)
		{
			throw ElpidaException("Tiled Svg rasterization needs the image from TiledSvgSetupTask as input");
		}
		_image = &imageData->GetImage();
		_canvas = &imageData->GetCanvas();

		// the average tile: the tiles at the right and bottom edges can be smaller
		_pixelsPerTile = _image->GetPixelCount() / _image->GetTileCount();
	}

	void TiledSvgRasterizationTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			_canvas->RasterizeNextTile(*_image, _rasterizer, _superSampler);
		});
	}

	Size TiledSvgRasterizationTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	SharedPtr<AbstractTaskData> TiledSvgRasterizationTask::Finalize()
	{
		_image = nullptr;
		_canvas = nullptr;
		return std::move(_inputData);
	}

	Size TiledSvgRasterizationTask::GetProcessedDataSize() const
	{
		return _pixelsPerTile;
	}

	TaskInfo TiledSvgRasterizationTask::DoGetInfo() const
	{
		return {
				"Tiled Svg Rasterization",
				"Rasterizes a calculated Svg document, all threads sharing the tiles of one image",
				"pixels",
				"How many pixels per second are calculated on average",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> TiledSvgRasterizationTask::DoDuplicate() const
	{
		return std::make_unique<TiledSvgRasterizationTask>(_superSampler.GetSampleCount());
	}
}
