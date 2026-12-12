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

#include "SpectrogramTask.hpp"
#include "FFTCalculator.hpp"

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/RawTaskData.hpp"

#include <cmath>
#include <cstdint>

namespace Elpida::Benchmarks::Math
{
	SpectrogramTask::~SpectrogramTask() = default;

	void SpectrogramTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		const auto samples = _input->GetSize() / sizeof(std::int16_t);
		if (samples < FrameSize)
		{
			throw ElpidaException("SpectrogramTask requires at least ", FrameSize, " samples");
		}
		const auto frames = (samples - FrameSize) / Hop + 1;
		_output = std::make_shared<RawTaskData>(_input->GetAllocator());
		_output->Allocate(frames * Bins * sizeof(Float));

		// Hann window
		_window.resize(FrameSize);
		for (std::size_t i = 0; i < FrameSize; ++i)
		{
			_window[i] = static_cast<Float>(0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * i / (FrameSize - 1)));
		}
		_frame.resize(FrameSize);
	}

	SharedPtr<AbstractTaskData> SpectrogramTask::Finalize()
	{
		return std::move(_output);
	}

	Size SpectrogramTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void SpectrogramTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		// 16-bit little-endian PCM (every supported target is little-endian)
		const auto samples = reinterpret_cast<const std::int16_t*>(_input->GetData());
		const auto sampleCount = _input->GetSize() / sizeof(std::int16_t);
		const auto spectrogram = reinterpret_cast<Float*>(_output->GetData());
		Exec([&]()
		{
			auto out = spectrogram;
			for (std::size_t start = 0; start + FrameSize <= sampleCount; start += Hop)
			{
				for (std::size_t i = 0; i < FrameSize; ++i)
				{
					_frame[i] = std::complex<Float>(samples[start + i] * (Float(1) / 32768) * _window[i], 0);
				}
				FFTCalculator::CalculateFFTInPlace(_frame);
				// Power in decibels
				for (std::size_t k = 0; k < Bins; ++k)
				{
					out[k] = Float(10) * std::log10(std::norm(_frame[k]) + Float(1e-12));
				}
				out += Bins;
			}
		});
	}

	TaskInfo SpectrogramTask::DoGetInfo() const
	{
		return {
				"Spectrogram",
				"Computes the spectrogram of audio: 2048-point FFTs of Hann-windowed frames, hop 512",
				"B",
				"The rate of analysis (PCM bytes)",
				ResultType::Throughput
		};
	}

	Size SpectrogramTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> SpectrogramTask::DoDuplicate() const
	{
		return std::make_unique<SpectrogramTask>();
	}
} // Elpida::Benchmarks::Math
