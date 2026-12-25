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

#ifndef ELPIDA_PARALLELZLIBCOMPRESSIONTASK_HPP
#define ELPIDA_PARALLELZLIBCOMPRESSIONTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Core/Vector.hpp"
#include "Elpida/Core/SharedPtr.hpp"
#include "zlib.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace Elpida::Benchmarks::Compression
{
	/**
	 * @brief Compresses one input in blocks, as pigz does: each iteration compresses one block (raw deflate), primed
	 * with the 32 KB before it as the dictionary. With several threads (ConcurrencyMode::ShareInput) all threads share
	 * the input and take blocks from one counter, round after round: faster threads compress more blocks. Every thread
	 * has its own compressor and output buffer.
	 */
	class ParallelZlibCompressionTask final : public MicroTask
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

		ParallelZlibCompressionTask(std::size_t blockSize, int level);
		~ParallelZlibCompressionTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr std::size_t DictionarySize = 32768;

		class alignas(64) BlockCounter final	// own cache line: every thread updates it
		{
		public:
			/// The next block's number, counting up from 0 across all threads
			[[nodiscard]]
			std::uint64_t TakeNext()
			{
				return _next.fetch_add(1, std::memory_order_relaxed);
			}
		private:
			std::atomic<std::uint64_t> _next{ 0 };
		};

		ParallelZlibCompressionTask(std::size_t blockSize, int level, SharedPtr<BlockCounter> counter);

		z_stream _zStream;
		SharedPtr<AbstractTaskData> _input;
		SharedPtr<BlockCounter> _counter;	// the same for this task and every duplicate
		Vector<unsigned char> _output;
		std::size_t _blockSize;
		std::size_t _blockCount = 0;
		int _level;
		bool _initialized = false;
	};
}

#endif //ELPIDA_PARALLELZLIBCOMPRESSIONTASK_HPP
