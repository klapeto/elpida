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

#include "TiledSvgSetupTask.hpp"

#include "TiledSvgImageData.hpp"
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/SimpleTaskData.hpp"

namespace Elpida::Benchmarks::Image
{
	TiledSvgSetupTask::TiledSvgSetupTask(std::size_t tileSize, std::size_t threadsPerImage)
			:_tileSize(tileSize), _threadsPerImage(threadsPerImage)
	{
		if (_tileSize == 0 || _threadsPerImage == 0)
		{
			throw ElpidaException("Tiled Svg rasterization needs a tile size and threads per image of at least 1");
		}
	}

	void TiledSvgSetupTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
		if (dynamic_cast<SimpleTaskData<SvgCalculatedDocument<SvgFloat>>*>(_inputData.get()) == nullptr)
		{
			throw ElpidaException("Tiled Svg rasterization needs a calculated Svg document as input");
		}
	}

	void TiledSvgSetupTask::DoRun()
	{
		auto& document = static_cast<SimpleTaskData<SvgCalculatedDocument<SvgFloat>>*>(_inputData.get())
				->GetUnderlyingData();
		_outputData = std::make_shared<TiledSvgImageData>(std::make_shared<TiledSvgImage>(document, _tileSize),
				_inputData->GetAllocator(), _threadsPerImage);
	}

	SharedPtr<AbstractTaskData> TiledSvgSetupTask::Finalize()
	{
		_inputData.reset();
		return std::move(_outputData);
	}

	Size TiledSvgSetupTask::GetProcessedDataSize() const
	{
		return 0;
	}

	TaskInfo TiledSvgSetupTask::DoGetInfo() const
	{
		return {
				"Tiled Svg setup",
				"Builds the image and its tiles",
				"",
				"",
				ResultType::Throughput
		};
	}

	UniquePtr<Task> TiledSvgSetupTask::DoDuplicate() const
	{
		return std::make_unique<TiledSvgSetupTask>(_tileSize, _threadsPerImage);
	}
}
