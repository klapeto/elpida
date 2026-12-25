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

#include "Elpida/Platform/CpuAvailability.hpp"

namespace Elpida
{
	CpuAvailability::CpuAvailability(int allowed, int online, double quota)
			:_allowed(allowed), _online(online), _quota(quota)
	{
	}

	bool CpuAvailability::IsAffinityRestricted() const
	{
		return _allowed > 0 && _online > 0 && _allowed < _online;
	}

	bool CpuAvailability::IsQuotaRestricted() const
	{
		auto cpus = _allowed > 0 ? _allowed : _online;
		return _quota > 0.0 && cpus > 0 && _quota < cpus - 0.01;
	}

	bool CpuAvailability::IsRestricted() const
	{
		return IsAffinityRestricted() || IsQuotaRestricted();
	}
} // Elpida
