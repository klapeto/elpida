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

#ifndef ELPIDA_BENCHMARKS_GAMES_NULLBUFFER_HPP
#define ELPIDA_BENCHMARKS_GAMES_NULLBUFFER_HPP

#include <streambuf>

namespace Elpida::Benchmarks::Games
{
	/// A stream buffer that discards everything written to it
	class NullBuffer final : public std::streambuf
	{
	protected:
		int overflow(int c) override
		{
			return c;
		}
	};
} // Elpida::Benchmarks::Games

#endif //ELPIDA_BENCHMARKS_GAMES_NULLBUFFER_HPP
