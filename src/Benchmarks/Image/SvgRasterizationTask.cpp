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

#include "ImageTaskData.hpp"
#include "Utilities.hpp"
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Float.hpp"
#include "Elpida/Core/SimpleTaskData.hpp"

#include <cmath>

namespace Elpida::Benchmarks::Image
{
	void SvgRasterizationTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_inputData = std::move(inputData);
		auto ptr = dynamic_cast<SimpleTaskData<SvgCalculatedDocument<SvgFloat>>*>(_inputData.get());
		if (ptr == nullptr)
		{
			throw ElpidaException("Svg rasterization needs a calculated Svg document as input");
		}

		auto& document = ptr->GetUnderlyingData();
		auto& viewPort = document.GetViewPort();
		const auto width = static_cast<std::size_t>(std::ceil(viewPort.GetWidth()));
		const auto height = static_cast<std::size_t>(std::ceil(viewPort.GetHeight()));

		_backDrop = SvgBackDrop<SvgFloat>(width, height);
		auto fragments = SvgDirectRasterizer<SvgFloat>::FragmentDistinct(document, _backDrop, 1);
		if (fragments.empty())
		{
			throw ElpidaException("Svg rasterization needs a document with a non-empty view port");
		}
		_fragment = std::move(fragments.front());
		_pixelsPerImage = Utilities::CalculateTotalPixelsRendered(document.GetRootShape());
	}

	void SvgRasterizationTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			_rasterizer.Rasterize(_fragment, _backDrop, _superSampler);
		});
	}

	SharedPtr<AbstractTaskData> SvgRasterizationTask::Finalize()
	{
		auto& colorData = _backDrop.GetColorData();
		auto image = std::make_shared<ImageTaskData>(_inputData->GetAllocator(), _backDrop.GetWidth(),
				_backDrop.GetHeight(), 4, sizeof(Float));

		// The backdrop already holds straight (non premultiplied) colors
		image->Allocate(colorData.size() * 4 * sizeof(Float));
		auto data = reinterpret_cast<Float*>(image->GetData());
		for (std::size_t i = 0; i < colorData.size(); ++i)
		{
			auto& color = colorData[i];
			auto pixel = data + i * 4;
			pixel[0] = color.R();
			pixel[1] = color.G();
			pixel[2] = color.B();
			pixel[3] = color.A();
		}

		_fragment = SvgRenderFragment<SvgFloat>(0, 0, 0, 0);
		_backDrop = SvgBackDrop<SvgFloat>();
		_inputData.reset();
		return image;
	}

	// The pixels of one image: each shape's bounds clipped to the image (as the original)
	Size SvgRasterizationTask::GetProcessedDataSize() const
	{
		return _pixelsPerImage;
	}

	SvgRasterizationTask::SvgRasterizationTask(std::size_t subSamples)
		: _superSampler(subSamples), _fragment(0, 0, 0, 0)
	{
	}

	TaskInfo SvgRasterizationTask::DoGetInfo() const
	{
		return { "Svg Rasterization",
				 "Rasterizes a calculated Svg document",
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
		return std::make_unique<SvgRasterizationTask>(_superSampler.GetSampleCount());
	}
} // Elpida
