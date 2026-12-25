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

#ifndef ELPIDA_STARTGATE_HPP_
#define ELPIDA_STARTGATE_HPP_

#include "Elpida/Core/CpuPause.hpp"

#include <atomic>
#include <cstddef>

namespace Elpida
{
	/// Releases all threads of a concurrent run at the same moment: each woken thread checks in and spins until the
	/// coordinator, having seen every thread check in, opens the gate. No OS wake-up lies between the threads' starts.
	class StartGate final
	{
	 public:
		/// A thread is awake and about to wait (or failed before waiting: the coordinator must not wait for it)
		void CheckIn()
		{
			_ready.fetch_add(1, std::memory_order_acq_rel);
		}

		/// Spins until the gate is open
		void WaitUntilOpen() const
		{
			while (!_open.load(std::memory_order_acquire))
			{
				CpuPause();
			}
		}

		/// Spins until threadCount threads have checked in
		void WaitForCheckIns(std::size_t threadCount) const
		{
			while (_ready.load(std::memory_order_acquire) < threadCount)
			{
				CpuPause();
			}
		}

		void Open()
		{
			_open.store(true, std::memory_order_release);
		}

		StartGate() = default;
		StartGate(const StartGate&) = delete;
		StartGate(StartGate&&) = delete;
		StartGate& operator=(const StartGate&) = delete;
		StartGate& operator=(StartGate&&) = delete;
		~StartGate() = default;
	 private:
		std::atomic<std::size_t> _ready{ 0 };
		std::atomic<bool> _open{ false };
	};

} // Elpida

#endif //ELPIDA_STARTGATE_HPP_
