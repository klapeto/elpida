////////////////////////////////////////////////////////////////////////////////
//  Copyright (c) 2026 Ioannis Panagiotopoulos
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <https://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////////////

//
// Created by klapeto on 22/11/26.
//

#ifndef ELPIDA_CANCELLATIONTOKEN_HPP
#define ELPIDA_CANCELLATIONTOKEN_HPP

#include <atomic>

namespace Elpida
{
	class CancellationToken
	{
	public:
		bool IsCancellationRequested() const
		{
			return _isCancelled.load(std::memory_order_relaxed);
		}

		bool KeepGoing() const
		{
			return !IsCancellationRequested();
		}

		void Reset()
		{
			_isCancelled.store(false, std::memory_order_relaxed);
		}

		void Cancel()
		{
			_isCancelled.store(true, std::memory_order_relaxed);
		}

		CancellationToken() = default;
		CancellationToken(const CancellationToken&) = delete;
		CancellationToken(CancellationToken&&) = delete;
		CancellationToken& operator=(CancellationToken const&) = delete;
		CancellationToken& operator=(CancellationToken&&) = delete;
		~CancellationToken() = default;
	private:
		std::atomic<bool> _isCancelled{false};
	};
} // Elpida

#endif //ELPIDA_CANCELLATIONTOKEN_HPP
