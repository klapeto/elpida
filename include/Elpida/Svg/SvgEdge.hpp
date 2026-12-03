/*
 *  Copyright (c) 2025  Ioannis Panagiotopoulos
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

//
// Created by klapeto on 22/1/2024.
//

#ifndef ELPIDA_SVG_SVGRASTERIZEREDGE_HPP
#define ELPIDA_SVG_SVGRASTERIZEREDGE_HPP

#include "Elpida/Svg/SvgPoint.hpp"

namespace Elpida
{
	template<typename T>
	class SvgEdge
	{
	public:
		[[nodiscard]]
		SvgPoint<T>& GetA()
		{
			return _a;
		}

		[[nodiscard]]
		SvgPoint<T>& GetB()
		{
			return _b;
		}

		[[nodiscard]]
		const SvgPoint<T>& GetA() const
		{
			return _a;
		}

		[[nodiscard]]
		const SvgPoint<T>& GetB() const
		{
			return _b;
		}

		void Clip(const SvgEdge<T>& clipEdge)
		{
			_a.ToMin(clipEdge.GetA());
			_b.ToMin(clipEdge.GetB());
		}

		[[nodiscard]]
		int GetDirection() const
		{
			return _direction;
		}

		void Transform(const SvgTransform<T>& transform)
		{
			_a.Transform(transform);
			_b.Transform(transform);
		}

		SvgEdge()
				:_direction(0)
		{
		}

		SvgEdge(const SvgPoint<T>& a, const SvgPoint<T>& b, const int direction)
				:_a(a), _b(b), _direction(direction)
		{
		}

		SvgEdge(const SvgEdge&) = default;
		SvgEdge(SvgEdge&&) noexcept = default;
		SvgEdge& operator=(const SvgEdge&) noexcept = default;
		SvgEdge& operator=(SvgEdge&&) noexcept = default;
		~SvgEdge() = default;
	private:
		SvgPoint<T> _a;
		SvgPoint<T> _b;
		int _direction;
	};
} // Elpida

#endif //ELPIDA_SVG_SVGRASTERIZEREDGE_HPP
