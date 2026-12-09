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

#include "Elpida/Core/ProcessorWaker.hpp"

#include <functional>

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Topology/TopologyInfo.hpp"

namespace Elpida
{
	bool ProcessorWaker::WaitUntilPinned() const
	{
		while (_pinned.load(std::memory_order_acquire) < _processorCount)
		{
			if (_failed.load(std::memory_order_acquire) > 0)
			{
				return false;
			}
			std::this_thread::sleep_for(MilliSeconds(1));	// sleep: spinning here would take a processor from them
		}
		return true;
	}

	void ProcessorWaker::Stop()
	{
		_stop.store(true, std::memory_order_release);
		for (auto& thread : _threads)
		{
			thread.join();
		}
		_threads.clear();
	}

	ProcessorWaker::ProcessorWaker(const Vector<Ref<const ProcessingUnitNode>>& processors,
			const TopologyInfo& topologyInfo, Duration timeLimit)
			: _processorCount(processors.size())
	{
		auto deadline = Timer::now() + std::chrono::duration_cast<Timer::duration>(timeLimit);
		_threads.reserve(processors.size());
		try
		{
			for (auto& processor : processors)
			{
				_threads.emplace_back(&ProcessorWaker::ThreadProcedure, this, processor.get().GetOsIndex().value(),
						std::cref(topologyInfo), deadline);
			}
		}
		catch (...)
		{
			Stop();
			throw;
		}
	}

	ProcessorWaker::~ProcessorWaker()
	{
		Stop();
	}

	void ProcessorWaker::ThreadProcedure(unsigned int processorId, const TopologyInfo& topologyInfo,
			TimeStamp deadline)
	{
		bool pinned = false;
		while (!_stop.load(std::memory_order_acquire))
		{
			if (!pinned)
			{
				try
				{
					topologyInfo.PinThreadToProcessor(processorId);
					pinned = true;
					_pinned.fetch_add(1, std::memory_order_acq_rel);
				}
				catch (const ElpidaException&)
				{
					if (Timer::now() > deadline)
					{
						_failed.fetch_add(1, std::memory_order_acq_rel);
						return;
					}
				}
			}
			std::this_thread::yield();	// busy for the processor, but give way to the threads being prepared
		}
	}
} // Elpida
