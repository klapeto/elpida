// TEST-ONLY candidate: parallel spectrogram (see ParallelSpectrogram.cpp).
#pragma once

#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Core/Float.hpp"

#include <atomic>
#include <complex>
#include <cstdint>
#include <memory>
#include <vector>

namespace Elpida::Benchmarks::Candidates3
{
	class ParallelSpectrogramTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;
		SharedPtr<AbstractTaskData> Finalize() override;
		Size GetProcessedDataSize() const override;
		ConcurrencyMode GetAllowedConcurrency() const override { return ConcurrencyMode::ShareInput; }

		ParallelSpectrogramTask();
		~ParallelSpectrogramTask() override = default;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;
		TaskInfo DoGetInfo() const override;
		Size GetOperationsPerformedPerRun() override;
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr std::size_t FrameSize = 2048;
		static constexpr std::size_t Hop = 512;
		static constexpr std::size_t Bins = FrameSize / 2 + 1;
		static constexpr std::size_t ChunkFrames = 16;

		struct alignas(64) ChunkCounter	// own cache line: every thread updates it
		{
			std::atomic<std::uint64_t> next{ 0 };
		};

		explicit ParallelSpectrogramTask(std::shared_ptr<ChunkCounter> counter);

		SharedPtr<AbstractTaskData> _input;
		std::shared_ptr<ChunkCounter> _counter;	// the same for this task and every duplicate
		std::vector<Float> _window;
		std::vector<std::complex<Float>> _frame;
		std::vector<Float> _output;
		std::size_t _frames = 0;
		std::size_t _chunks = 0;
	};
}
