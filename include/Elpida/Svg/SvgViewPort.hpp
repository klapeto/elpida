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

#ifndef ELPIDA_SVGVIEWPORT_HPP
#define ELPIDA_SVGVIEWPORT_HPP

#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{
	class XmlMap;

	template <typename T>
	class SvgViewPort
	{
	public:
		[[nodiscard]]
		const SvgLength<T>& GetX() const
		{
			return _x;
		}

		[[nodiscard]]
		const SvgLength<T>& GetY() const
		{
			return _y;
		}

		[[nodiscard]]
		const SvgLength<T>& GetWidth() const
		{
			return _width;
		}

		[[nodiscard]]
		const SvgLength<T>& GetHeight() const
		{
			return _height;
		}

		SvgViewPort()
			: _width(300.0, SvgUnits::Px), _height(150.0, SvgUnits::Px)
		{
		}

		explicit SvgViewPort(const XmlMap& properties)
			: SvgViewPort()
		{
			_x = SvgLength<T>(properties.GetValue("x"));
			_y = SvgLength<T>(properties.GetValue("y"));

			auto& widthStr = properties.GetValue("width");
			if (!widthStr.empty())
			{
				_width = SvgLength<T>(widthStr);
			}

			auto& heightStr = properties.GetValue("height");
			if (!heightStr.empty())
			{
				_height = SvgLength<T>(heightStr);
			}
		}

	private:
		SvgLength<T> _x;
		SvgLength<T> _y;
		SvgLength<T> _width;
		SvgLength<T> _height;
	};
} // Elpida

#endif //ELPIDA_SVGVIEWPORT_HPP
