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

#ifndef ELPIDA_CORE_PROCESSORWAKER_HPP
#define ELPIDA_CORE_PROCESSORWAKER_HPP

#include <thread>
#include <atomic>
#include <cstddef>

#include "Elpida/Core/Vector.hpp"
#include "Elpida/Core/Ref.hpp"
#include "Elpida/Core/Duration.hpp"
#include "Elpida/Core/Topology/ProcessingUnitNode.hpp"

namespace Elpida
{
	class TopologyInfo;

	// Keeps processors awake while a concurrent run's threads pin themselves. Android pauses idle big cores: a paused
	// processor is left out of every affinity mask and pinning a thread to it fails (EINVAL). One busy thread per
	// processor keeps trying to pin itself to its processor until the processor takes it, then stays busy there
	// (yielding to any other thread), so the processor stays up until Stop(). The same on every OS: where no processor
	// is paused every pin takes at once.
	class ProcessorWaker final
	{
	 public:
		// True once every busy thread is pinned; false if one could not pin within the time limit
		[[nodiscard]]
		bool WaitUntilPinned() const;

		void Stop();

		ProcessorWaker(const Vector<Ref<const ProcessingUnitNode>>& processors, const TopologyInfo& topologyInfo,
				Duration timeLimit);
		ProcessorWaker(const ProcessorWaker&) = delete;
		ProcessorWaker(ProcessorWaker&&) = delete;
		ProcessorWaker& operator=(const ProcessorWaker&) = delete;
		ProcessorWaker& operator=(ProcessorWaker&&) = delete;
		~ProcessorWaker();
	 private:
		Vector<std::thread> _threads;
		std::atomic<std::size_t> _pinned{ 0 };
		std::atomic<std::size_t> _failed{ 0 };
		std::atomic<bool> _stop{ false };
		std::size_t _processorCount;

		void ThreadProcedure(unsigned int processorId, const TopologyInfo& topologyInfo, TimeStamp deadline);
	};
} // Elpida

#endif //ELPIDA_CORE_PROCESSORWAKER_HPP
