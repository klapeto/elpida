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

#ifndef ELPIDA_PLATFORM_CPUAVAILABILITYLOADER_HPP_
#define ELPIDA_PLATFORM_CPUAVAILABILITYLOADER_HPP_

#include "Elpida/Core/Config.hpp"
#include "Elpida/Platform/CpuAvailability.hpp"

#include <string>

namespace Elpida
{
	class CpuAvailabilityLoader final
	{
	 public:
		/// For this process (on Linux the affinity is per thread: the calling thread's, which child processes inherit;
		/// on Windows the process affinity, which child processes inherit)
		[[nodiscard]]
		static CpuAvailability Load();

#if defined(ELPIDA_UNIX)
		/// The number of CPUs a sysfs CPU list file names ("0-3,6,7" in /sys/devices/system/cpu/possible); -1 if it
		/// can't be read or parsed
		[[nodiscard]]
		static int CountCpuListFile(const std::string& path);
#endif
	};

} // Elpida

#endif //ELPIDA_PLATFORM_CPUAVAILABILITYLOADER_HPP_
