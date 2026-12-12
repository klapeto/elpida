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

#include "ParallelZlibCompressionTask.hpp"

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/RawTaskData.hpp"

#include <algorithm>
#include <cstring>

namespace Elpida::Benchmarks::Compression
{
	// As ZlibCompressionTask: zlib allocates from the task data's allocator (only in Prepare: deflateReset does not
	// allocate)
	static voidpf Allocate(voidpf opaque, uInt items, uInt size)
	{
		auto* allocator = static_cast<Allocator*>(opaque);

		auto totalSize = items * size;
		auto* ptr = allocator->Allocate(totalSize + sizeof(std::size_t));

		if (ptr == nullptr) return ptr;

		*static_cast<std::size_t*>(ptr) = totalSize;
		return reinterpret_cast<void*>(reinterpret_cast<std::size_t>(ptr) + sizeof(std::size_t));
	}

	static void Free(voidpf opaque, voidpf address)
	{
		auto* allocator = static_cast<Allocator*>(opaque);

		auto realAddress = reinterpret_cast<void*>(reinterpret_cast<std::size_t>(address) - sizeof(std::size_t));
		auto size = *reinterpret_cast<std::size_t*>(realAddress);

		allocator->Deallocate(realAddress, size);
	}

	ParallelZlibCompressionTask::ParallelZlibCompressionTask(std::size_t blockSize, int level)
			:ParallelZlibCompressionTask(blockSize, level, std::make_shared<BlockCounter>())
	{
	}

	ParallelZlibCompressionTask::ParallelZlibCompressionTask(std::size_t blockSize, int level,
			std::shared_ptr<BlockCounter> counter)
			:_counter(std::move(counter)), _blockSize(blockSize), _level(level)
	{
		std::memset(&_zStream, 0, sizeof(z_stream));
		if (_blockSize == 0)
		{
			throw ElpidaException("Parallel zlib compression needs a block size above 0");
		}
	}

	void ParallelZlibCompressionTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		if (_input->GetSize() == 0)
		{
			throw ElpidaException("Parallel zlib compression needs input data");
		}
		_blockCount = (_input->GetSize() + _blockSize - 1) / _blockSize;

		_zStream.zalloc = Allocate;
		_zStream.zfree = Free;
		_zStream.opaque = _input->GetAllocator().get();

		// raw deflate (no zlib header, as pigz's blocks), 32 KB window
		auto result = deflateInit2(&_zStream, _level, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY);
		if (result != Z_OK)
		{
			throw ElpidaException("Failed to initialize zlib: ", _zStream.msg);
		}
		_initialized = true;
		_output.resize(deflateBound(&_zStream, static_cast<uLong>(_blockSize)));
	}

	void ParallelZlibCompressionTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		auto input = _input->GetData();
		auto size = _input->GetSize();

		Exec([&]()
		{
			const auto block = static_cast<std::size_t>(_counter->next.fetch_add(1, std::memory_order_relaxed)
					% _blockCount);
			const auto start = block * _blockSize;
			const auto length = std::min(_blockSize, size - start);

			deflateReset(&_zStream);
			if (start > 0)
			{
				const auto dictionary = std::min(DictionarySize, start);
				deflateSetDictionary(&_zStream, reinterpret_cast<const Bytef*>(input + start - dictionary),
						static_cast<uInt>(dictionary));
			}

			_zStream.next_in = reinterpret_cast<Bytef*>(input + start);
			_zStream.avail_in = static_cast<uInt>(length);
			_zStream.next_out = _output.data();
			_zStream.avail_out = static_cast<uInt>(_output.size());

			if (deflate(&_zStream, Z_FINISH) != Z_STREAM_END)
			{
				throw ElpidaException("Failed to deflate a block with zlib");
			}
		});
	}

	SharedPtr<AbstractTaskData> ParallelZlibCompressionTask::Finalize()
	{
		return std::move(_input);
	}

	// the average block
	Size ParallelZlibCompressionTask::GetProcessedDataSize() const
	{
		return _input->GetSize() / _blockCount;
	}

	TaskInfo ParallelZlibCompressionTask::DoGetInfo() const
	{
		return TaskInfo("Parallel zlib compression",
				"Compresses one input in blocks with zlib, all threads sharing the blocks",
				"B",
				"The rate of compression",
				ResultType::Throughput);
	}

	Size ParallelZlibCompressionTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> ParallelZlibCompressionTask::DoDuplicate() const
	{
		return UniquePtr<Task>(new ParallelZlibCompressionTask(_blockSize, _level, _counter));
	}

	ParallelZlibCompressionTask::~ParallelZlibCompressionTask()
	{
		if (_initialized)
		{
			deflateEnd(&_zStream);
		}
	}
}
