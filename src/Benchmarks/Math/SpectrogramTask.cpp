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

#include <cmath>
#include <cstdint>

namespace Elpida::Benchmarks::Math
{
	SpectrogramTask::SpectrogramTask()
			:SpectrogramTask(std::make_shared<ChunkCounter>())
	{
	}

	SpectrogramTask::SpectrogramTask(std::shared_ptr<ChunkCounter> counter)
			:_counter(std::move(counter))
	{
	}

	SpectrogramTask::~SpectrogramTask() = default;

	void SpectrogramTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		const auto samples = _input->GetSize() / sizeof(std::int16_t);
		if (samples < FrameSize)
		{
			throw ElpidaException("SpectrogramTask requires at least ", FrameSize, " samples");
		}
		_frames = (samples - FrameSize) / Hop + 1;
		_chunks = (_frames + ChunkFrames - 1) / ChunkFrames;

		// Hann window
		_window.resize(FrameSize);
		for (std::size_t i = 0; i < FrameSize; ++i)
		{
			_window[i] = static_cast<Float>(0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * i / (FrameSize - 1)));
		}
		_frame.resize(FrameSize);
		_output.resize(ChunkFrames * Bins);
	}

	SharedPtr<AbstractTaskData> SpectrogramTask::Finalize()
	{
		return std::move(_input);
	}

	// the average chunk's PCM bytes
	Size SpectrogramTask::GetProcessedDataSize() const
	{
		return _input->GetSize() / _chunks;
	}

	void SpectrogramTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		// 16-bit little-endian PCM (every supported target is little-endian)
		const auto samples = reinterpret_cast<const std::int16_t*>(_input->GetData());
		Exec([&]()
		{
			const auto chunk = static_cast<std::size_t>(_counter->next.fetch_add(1, std::memory_order_relaxed)
					% _chunks);
			const auto first = chunk * ChunkFrames;
			const auto last = first + ChunkFrames < _frames ? first + ChunkFrames : _frames;
			auto out = _output.data();
			for (std::size_t f = first; f < last; ++f)
			{
				const auto start = f * Hop;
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
				"Computes the spectrogram of audio in chunks of 16 frames (2048-point FFTs of Hann-windowed frames, hop 512), all threads sharing the chunks",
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
		return UniquePtr<Task>(new SpectrogramTask(_counter));
	}
} // Elpida::Benchmarks::Math
