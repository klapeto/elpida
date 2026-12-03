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
// Created by klapeto on 24/3/2024.
//

#ifndef ELPIDA_SVGELLIPSE_HPP
#define ELPIDA_SVGELLIPSE_HPP

#include <vector>

#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgPathGenerator.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{
	template<typename T>
	class SvgEllipse
	{
	public:
		[[nodiscard]]
		std::vector<SvgPathInstance<T>> CalculatePaths(const SvgBaseCalculationContext<T>& calculationContext) const
		{
			auto& viewBox = calculationContext.GetViewBox();
			auto cx = _cx.CalculateValue(calculationContext, viewBox.GetMinX(), viewBox.GetWidth());
			auto cy = _cy.CalculateValue(calculationContext, viewBox.GetMinY(), viewBox.GetHeight());
			auto rx = std::abs(_rx.CalculateValue(calculationContext, viewBox.GetWidth()));
			auto ry = std::abs(_ry.CalculateValue(calculationContext, viewBox.GetHeight()));

			if (rx > 0.0 && ry > 0.0)
			{
				SvgPathGenerator<T> generator;
				generator.MoveTo(SvgPoint<T>(cx + rx, cy));

				auto kappa = SvgPathGenerator<T>::Kappa;
				generator.CubicBezTo(SvgPoint<T>(cx + rx, cy + ry * kappa),
						SvgPoint<T>(cx + rx * kappa, cy + ry),
						SvgPoint<T>(cx, cy + ry));

				generator.CubicBezTo(SvgPoint<T>(cx - rx * kappa, cy + ry),
						SvgPoint<T>(cx - rx, cy + ry * kappa),
						SvgPoint<T>(cx - rx, cy));

				generator.CubicBezTo(SvgPoint<T>(cx - rx, cy - ry * kappa),
						SvgPoint<T>(cx - rx * kappa, cy - ry),
						SvgPoint<T>(cx, cy - ry));

				generator.CubicBezTo(SvgPoint(cx + rx * kappa, cy - ry),
						SvgPoint(cx + rx, cy - ry * kappa),
						SvgPoint(cx + rx, cy));

				generator.CommitPath(true);
				return std::move(generator.GetPaths());
			}

			return {};
		}

		explicit SvgEllipse(const XmlMap& properties)
		{
			_cx = SvgLength<T>(properties.GetValue("cx"));
			_cy = SvgLength<T>(properties.GetValue("cy"));
			_rx = SvgLength<T>(properties.GetValue("rx"));
			_ry = SvgLength<T>(properties.GetValue("ry"));
		}

	private:
		SvgLength<T> _cx;
		SvgLength<T> _cy;
		SvgLength<T> _rx;
		SvgLength<T> _ry;
	};

} // Elpida

#endif //ELPIDA_SVGELLIPSE_HPP
