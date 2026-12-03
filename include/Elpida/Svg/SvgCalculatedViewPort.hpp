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
// Created by klapeto on 9/3/2024.
//

#ifndef ELPIDA_SVGCALCULATEDVIEWPORT_HPP
#define ELPIDA_SVGCALCULATEDVIEWPORT_HPP

namespace Elpida
{
	template <typename T>
	class SvgCalculatedViewPort
	{
	public:
		[[nodiscard]]
		T GetX() const
		{
			return _x;
		}

		[[nodiscard]]
		T GetY() const
		{
			return _y;
		}

		[[nodiscard]]
		T GetWidth() const
		{
			return _width;
		}

		[[nodiscard]]
		T GetHeight() const
		{
			return _height;
		}

		SvgCalculatedViewPort()
			: _x(0.0), _y(0.0), _width(0.0), _height(0.0)
		{
		}

		SvgCalculatedViewPort(T x, T y, T width, T height)
			: _x(x), _y(y), _width(width), _height(height)
		{
		}

	private:
		T _x;
		T _y;
		T _width;
		T _height;
	};
} // Elpida

#endif //ELPIDA_SVGCALCULATEDVIEWPORT_HPP
