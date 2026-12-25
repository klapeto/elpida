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

#ifndef ELPIDA_BENCHMARKS_GAMES_COUTREDIRECT_HPP
#define ELPIDA_BENCHMARKS_GAMES_COUTREDIRECT_HPP

#include <iostream>
#include <streambuf>

namespace Elpida::Benchmarks::Games
{
	/// Sends std::cout to another buffer while it lives
	class CoutRedirect final
	{
	public:
		explicit CoutRedirect(std::streambuf* buffer)
				: _old(std::cout.rdbuf(buffer))
		{
		}

		~CoutRedirect()
		{
			std::cout.rdbuf(_old);
		}

		CoutRedirect(const CoutRedirect&) = delete;
		CoutRedirect(CoutRedirect&&) = delete;
		CoutRedirect& operator=(const CoutRedirect&) = delete;
		CoutRedirect& operator=(CoutRedirect&&) = delete;
	private:
		std::streambuf* _old;
	};
} // Elpida::Benchmarks::Games

#endif //ELPIDA_BENCHMARKS_GAMES_COUTREDIRECT_HPP
