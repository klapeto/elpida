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
// Created by klapeto on 28/11/26.
//

#ifndef ELPIDA_SVGUSE_HPP
#define ELPIDA_SVGUSE_HPP

#include <string>

#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgColor.hpp"
#include "Elpida/Svg/SvgLength.hpp"

namespace Elpida
{
	template<typename T>
	class SvgUse
	{
	public:
		[[nodiscard]]
		const std::string& GetHref() const
		{
			return _href;
		}

		explicit SvgUse(const XmlMap& properties)
		{
			SvgUtilities::ConditionallyAssignProperty(properties, "fill", _fill);
			SvgUtilities::ConditionallyAssignProperty(properties, "xlink:href", _href);
			SvgUtilities::ConditionallyAssignProperty(properties, "href", _href);
			SvgUtilities::ConditionallyAssignProperty(properties, "x", _x);
			SvgUtilities::ConditionallyAssignProperty(properties, "y", _y);
			SvgUtilities::ConditionallyAssignProperty(properties, "width", _width);
			SvgUtilities::ConditionallyAssignProperty(properties, "height", _height);
		}
	private:
		std::string _href;
		SvgLength<T> _x;
		SvgLength<T> _y;
		SvgLength<T> _width;
		SvgLength<T> _height;
		std::optional<SvgColor<T>> _fill;
	};
} // Elpida

#endif //ELPIDA_SVGUSE_HPP
