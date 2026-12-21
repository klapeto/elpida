// TEST-ONLY candidate: the Spectrogram benchmark's analysis shared by all threads, as parallel zlib shares its
// blocks: the frames are split into chunks of 16 (hop 512, 2048-point FFT, the same code and input as Spectrogram);
// each iteration takes the next chunk from one counter shared by all threads (ConcurrencyMode::ShareInput) and writes
// its rows into the thread's own buffer. With one thread it is the Spectrogram benchmark in chunks.
#include "ParallelSpectrogram.hpp"

#include "FFTCalculator.hpp"
#include "Elpida/Core/ElpidaException.hpp"

#include <cmath>
#include <cstdint>

namespace Elpida::Benchmarks::Candidates3
{
	using Math::FFTCalculator;

	ParallelSpectrogramTask::ParallelSpectrogramTask()
			:ParallelSpectrogramTask(std::make_shared<ChunkCounter>())
	{
	}

	ParallelSpectrogramTask::ParallelSpectrogramTask(std::shared_ptr<ChunkCounter> counter)
			:_counter(std::move(counter))
	{
	}

	void ParallelSpectrogramTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		const auto samples = _input->GetSize() / sizeof(std::int16_t);
		if (samples < FrameSize) throw ElpidaException("ParallelSpectrogramTask requires at least ", FrameSize, " samples");
		_frames = (samples - FrameSize) / Hop + 1;
		_chunks = (_frames + ChunkFrames - 1) / ChunkFrames;
		_window.resize(FrameSize);
		for (std::size_t i = 0; i < FrameSize; ++i)
		{
			_window[i] = static_cast<Float>(0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * i / (FrameSize - 1)));
		}
		_frame.resize(FrameSize);
		_output.resize(ChunkFrames * Bins);
	}

	SharedPtr<AbstractTaskData> ParallelSpectrogramTask::Finalize()
	{
		return std::move(_input);
	}

	// the average chunk's PCM bytes, as Spectrogram counts the whole input
	Size ParallelSpectrogramTask::GetProcessedDataSize() const
	{
		return _input->GetSize() / _chunks;
	}

	void ParallelSpectrogramTask::DoRunImpl(const CancellationToken&)
	{
		const auto samples = reinterpret_cast<const std::int16_t*>(_input->GetData());
		Exec([&]()
		{
			const auto chunk = static_cast<std::size_t>(_counter->next.fetch_add(1, std::memory_order_relaxed) % _chunks);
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
				for (std::size_t k = 0; k < Bins; ++k)
				{
					out[k] = Float(10) * std::log10(std::norm(_frame[k]) + Float(1e-12));
				}
				out += Bins;
			}
		});
	}

	TaskInfo ParallelSpectrogramTask::DoGetInfo() const
	{
		return { "Parallel spectrogram", "Spectrogram in chunks of 16 frames, all threads sharing the chunks", "B",
				 "The rate of analysis (PCM bytes)", ResultType::Throughput };
	}

	Size ParallelSpectrogramTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> ParallelSpectrogramTask::DoDuplicate() const
	{
		return UniquePtr<Task>(new ParallelSpectrogramTask(_counter));
	}
}
