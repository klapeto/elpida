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

#ifndef ELPIDA_PLATFORM_CPUAVAILABILITY_HPP_
#define ELPIDA_PLATFORM_CPUAVAILABILITY_HPP_

namespace Elpida
{
	/// How much of the machine's CPUs this process, and the benchmark processes it starts (which inherit it), may use
	/// (docs/development/cpu-availability.md). Results from a restricted run are not uploaded: they are lower than the
	/// CPU can do and the uploaded topology shows only the allowed cores.
	class CpuAvailability final
	{
	 public:
		/// The CPUs this process may run on (affinity, cpuset, job object affinity); -1 if unknown
		[[nodiscard]]
		int GetAllowed() const
		{
			return _allowed;
		}

		/// The online CPUs; -1 if unknown. Offline CPUs don't count: on desktop that's SMT or cores disabled by the
		/// user (a real configuration, visible in the topology); on Android, parked cores
		[[nodiscard]]
		int GetOnline() const
		{
			return _online;
		}

		/// A CPU time quota in CPUs (2.5 = two and a half CPUs' worth of time: cgroup cpu.max / cpu.cfs_quota_us,
		/// Windows job object CPU rate cap); -1 if none or unknown
		[[nodiscard]]
		double GetQuota() const
		{
			return _quota;
		}

		/// Fewer allowed CPUs than online ones
		[[nodiscard]]
		bool IsAffinityRestricted() const;

		/// A quota below the CPUs the process may run on
		[[nodiscard]]
		bool IsQuotaRestricted() const;

		[[nodiscard]]
		bool IsRestricted() const;

		CpuAvailability(int allowed, int online, double quota);
		CpuAvailability(const CpuAvailability&) = default;
		CpuAvailability(CpuAvailability&&) = default;
		CpuAvailability& operator=(const CpuAvailability&) = default;
		CpuAvailability& operator=(CpuAvailability&&) = default;
		~CpuAvailability() = default;
	 private:
		int _allowed;
		int _online;
		double _quota;
	};

} // Elpida

#endif //ELPIDA_PLATFORM_CPUAVAILABILITY_HPP_
