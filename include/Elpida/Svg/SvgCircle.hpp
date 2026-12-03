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

#ifndef ELPIDA_SVGCIRCLE_HPP
#define ELPIDA_SVGCIRCLE_HPP

#include <vector>

#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Svg/SvgPathGenerator.hpp"
#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{
	template<typename T>
	class SvgCircle
	{
	public:
		[[nodiscard]]
		std::vector<SvgPathInstance<T>> CalculatePaths(const SvgBaseCalculationContext<T>& calculationContext) const
		{
			auto& viewBox = calculationContext.GetViewBox();
			auto cx = _cx.CalculateValue(calculationContext, viewBox.GetMinX(), viewBox.GetWidth());
			auto cy = _cy.CalculateValue(calculationContext, viewBox.GetMinY(), viewBox.GetHeight());
			auto r = _r.CalculateValue(calculationContext, viewBox.GetLength());

			if (r > 0.0)
			{
				SvgPathGenerator<T> generator;
				generator.MoveTo(SvgPoint(cx + r, cy));

				auto kappa = SvgPathGenerator<T>::Kappa;
				generator.CubicBezTo(SvgPoint<T>(cx + r, cy + r * kappa),
						SvgPoint<T>(cx + r * kappa, cy + r),
						SvgPoint<T>(cx, cy + r));

				generator.CubicBezTo(SvgPoint<T>(cx - r * kappa, cy + r),
						SvgPoint<T>(cx - r, cy + r * kappa),
						SvgPoint<T>(cx - r, cy));

				generator.CubicBezTo(SvgPoint<T>(cx - r, cy - r * kappa),
						SvgPoint<T>(cx - r * kappa, cy - r),
						SvgPoint<T>(cx, cy - r));

				generator.CubicBezTo(SvgPoint<T>(cx + r * kappa, cy - r),
						SvgPoint<T>(cx + r, cy - r * kappa),
						SvgPoint<T>(cx + r, cy));

				generator.CommitPath(true);
				return std::move(generator.GetPaths());
			}
			return {};
		}

		explicit SvgCircle(const XmlMap& properties)
		{
			_cx = SvgLength<T>(properties.GetValue("cx"));
			_cy = SvgLength<T>(properties.GetValue("cy"));
			_r = SvgLength<T>(properties.GetValue("r"));
		}

	private:
		SvgLength<T> _cx;
		SvgLength<T> _cy;
		SvgLength<T> _r;
	};
} // Elpida

#endif //ELPIDA_SVGCIRCLE_HPP
