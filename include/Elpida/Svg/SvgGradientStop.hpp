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
// Created by klapeto on 7/12/2023.
//

#ifndef ELPIDA_SVG_SVGGRADIENTSTOP_HPP
#define ELPIDA_SVG_SVGGRADIENTSTOP_HPP

#include "Elpida/Svg/SvgColor.hpp"
#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Xml/XmlElement.hpp"

namespace Elpida
{
	class XmlElement;

	template <typename T>
	class SvgGradientStop
	{
	public:
		[[nodiscard]]
		const SvgColor<T>& GetColor() const
		{
			return _color;
		}

		[[nodiscard]]
		const SvgLength<T>& GetOffset() const
		{
			return _offset;
		}

		[[nodiscard]]
		const SvgLength<T>& GetGradientOpacity() const
		{
			return _opacity;
		}

		explicit SvgGradientStop(const XmlElement& element)
			: _color(SvgColor<T>::Black())
		{
			_properties = SvgUtilities::GetElementProperties(element);
			SvgUtilities::ConditionallyAssignProperty(_properties, "stop-color", _color);

			SvgLength<T> opacity(1.0, SvgUnits::Raw);
			if (auto& value = _properties.GetValue("stop-opacity"); !value.empty())
			{
				opacity = SvgLength<T>(value);
			}

			SvgLength<T> offset(0.0, SvgUnits::Raw);
			if (auto& value = _properties.GetValue("offset"); !value.empty())
			{
				offset = SvgLength<T>(value);
			}

			SanitizeCoordinate(offset);
			SanitizeCoordinate(opacity);

			_offset = offset;
			_opacity = opacity;
		}

	private:
		XmlMap _properties;
		SvgColor<T> _color;
		SvgLength<T> _offset;
		SvgLength<T> _opacity;

		static void SanitizeCoordinate(SvgLength<T>& coordinate)
		{
			switch (coordinate.GetUnits())
			{
			case SvgUnits::Percent:
				if (coordinate.GetValue() > 100.0)
				{
					coordinate = SvgLength<T>(100.0, SvgUnits::Percent);
				}
				break;
			case SvgUnits::Px:
				if (coordinate.GetValue() > 1.0)
				{
					coordinate = SvgLength<T>(1.0, SvgUnits::Px);
				}
				break;
			default:
				coordinate = SvgLength<T>(100.0, SvgUnits::Percent);
				break;
			}

			if (coordinate.GetValue() < 0.0)
			{
				coordinate = SvgLength<T>(0.0, coordinate.GetUnits());
			}
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGGRADIENTSTOP_HPP
