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

#ifndef ELPIDA_SPECTROGRAMTASK_HPP
#define ELPIDA_SPECTROGRAMTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Core/Float.hpp"
#include "Elpida/Core/Vector.hpp"
#include "Elpida/Core/SharedPtr.hpp"

#include <atomic>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace Elpida::Benchmarks::Math
{
	/**
	 * @brief Computes the spectrogram of a recording in chunks of frames: each iteration takes the next chunk from a
	 * counter and writes its rows into the task's own buffer. With several threads (ConcurrencyMode::ShareInput) all
	 * threads share the input and the counter, as Parallel zlib compression shares its blocks: faster threads analyse
	 * more chunks.
	 */
	class SpectrogramTask final : public MicroTask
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
			return ConcurrencyMode::ShareInput;
		}

		SpectrogramTask();
		SpectrogramTask(const SpectrogramTask&) = delete;
		SpectrogramTask(SpectrogramTask&&) noexcept = delete;
		SpectrogramTask& operator=(const SpectrogramTask&) = delete;
		SpectrogramTask& operator=(SpectrogramTask&&) noexcept = delete;
		~SpectrogramTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr std::size_t FrameSize = 2048;
		static constexpr std::size_t Hop = 512;
		static constexpr std::size_t Bins = FrameSize / 2 + 1;
		static constexpr std::size_t ChunkFrames = 16;

		class alignas(64) ChunkCounter final	// own cache line: every thread updates it
		{
		public:
			/// The next chunk's number, counting up from 0 across all threads
			[[nodiscard]]
			std::uint64_t TakeNext()
			{
				return _next.fetch_add(1, std::memory_order_relaxed);
			}
		private:
			std::atomic<std::uint64_t> _next{ 0 };
		};

		explicit SpectrogramTask(SharedPtr<ChunkCounter> counter);

		SharedPtr<AbstractTaskData> _input;
		SharedPtr<ChunkCounter> _counter;	// the same for this task and every duplicate
		Vector<Float> _window;
		Vector<std::complex<Float>> _frame;
		Vector<Float> _output;
		std::size_t _frames = 0;
		std::size_t _chunks = 0;
	};
} // Elpida::Benchmarks::Math

#endif //ELPIDA_SPECTROGRAMTASK_HPP
