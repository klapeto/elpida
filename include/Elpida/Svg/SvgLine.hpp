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
// Created by klapeto on 25/3/2024.
//

#ifndef ELPIDA_SVGLINE_HPP
#define ELPIDA_SVGLINE_HPP

#include <vector>

#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgPathGenerator.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{

	template<typename T>
	class SvgLine
	{
	public:
		[[nodiscard]]
		std::vector<SvgPathInstance<T>> CalculatePaths(const SvgBaseCalculationContext<T>& calculationContext) const
		{
			auto& viewBox = calculationContext.GetViewBox();
			auto x1 = _x1.CalculateValue(calculationContext, viewBox.GetMinX(), viewBox.GetWidth());
			auto y1 = _y1.CalculateValue(calculationContext, viewBox.GetMinY(), viewBox.GetHeight());

			auto x2 = _x2.CalculateValue(calculationContext, viewBox.GetMinX(), viewBox.GetWidth());
			auto y2 = _y2.CalculateValue(calculationContext, viewBox.GetMinY(), viewBox.GetHeight());

			SvgPathGenerator<T> generator;

			generator.MoveTo(SvgPoint(x1, y1));
			generator.LineTo(SvgPoint(x2, y2));
			generator.CommitPath(false);

			return std::move(generator.GetPaths());
		}

		explicit SvgLine(const XmlMap& properties)
		{
			_x1 = SvgLength<T>(properties.GetValue("x1"));
			_y1 = SvgLength<T>(properties.GetValue("y1"));
			_x2 = SvgLength<T>(properties.GetValue("x2"));
			_y2 = SvgLength<T>(properties.GetValue("y2"));
		}
	private:
		SvgLength<T> _x1;
		SvgLength<T> _y1;
		SvgLength<T> _x2;
		SvgLength<T> _y2;
	};

} // Elpida

#endif //ELPIDA_SVGLINE_HPP
