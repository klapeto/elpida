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
// Created by klapeto on 8/3/2024.
//

#ifndef ELPIDA_SVGRECTANGLE_HPP
#define ELPIDA_SVGRECTANGLE_HPP

#include <optional>

#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgPathGenerator.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{
	class XmlMap;

	template<typename T>
	class SvgRectangle
	{
	public:
		[[nodiscard]]
		std::vector<SvgPathInstance<T>> CalculatePaths(const SvgBaseCalculationContext<T>& calculationContext) const
		{
			auto& viewBox = calculationContext.GetViewBox();
			const auto x = _x.CalculateValue(calculationContext,
											 viewBox.GetMinX(),
											 viewBox.GetWidth());
			const auto y = _y.CalculateValue(calculationContext,
											 viewBox.GetMinY(),
											 viewBox.GetHeight());

			auto width = _width.CalculateValue(calculationContext, viewBox.GetWidth());
			if (width < 0.0)
			{
				width = 0.0;
			}

			auto height = _height.CalculateValue(calculationContext, viewBox.GetHeight());
			if (height < 0.0)
			{
				height = 0.0;
			}

			T rx = -1.0; // marks not set
			T ry = -1.0;

			if (_rX.has_value())
			{
				rx = std::abs(_rX->CalculateValue(calculationContext, viewBox.GetWidth()));
			}

			if (_rY.has_value())
			{
				ry = std::abs(_rY->CalculateValue(calculationContext, viewBox.GetHeight()));
			}


			if (rx < 0.0 && ry > 0.0) rx = ry;
			if (ry < 0.0 && rx > 0.0) ry = rx;
			if (rx < 0.0) rx = 0.0;
			if (ry < 0.0) ry = 0.0;
			if (rx > width / 2.0) rx = width / T(2.0);
			if (ry > height / 2.0) ry = height / T(2.0);

			if (width != 0.0 && height != 0.0)
			{
				SvgPathGenerator<T> generator;
				if (rx < 0.00001 || ry < 0.0001)
				{
					generator.MoveTo(SvgPoint<T>(x, y));
					generator.LineTo(SvgPoint<T>(x + width, y));
					generator.LineTo(SvgPoint<T>(x + width, y + height));
					generator.LineTo(SvgPoint<T>(x, y + height));
				}
				else
				{
					// Rounded rectangle
					auto kappa = SvgPathGenerator<T>::Kappa;

					generator.MoveTo(SvgPoint<T>(x + rx, y));
					generator.LineTo(SvgPoint<T>(x + width - rx, y));
					generator.CubicBezTo(SvgPoint<T>(x + width - rx * (1 - kappa), y),
										 SvgPoint<T>(x + width, y + ry * (1 - kappa)),
										 SvgPoint<T>(x + width, y + ry));
					generator.LineTo(SvgPoint<T>(x + width, y + height - ry));
					generator.CubicBezTo(SvgPoint<T>(x + width, y + height - ry * (1 - kappa)),
										 SvgPoint<T>(x + width - rx * (1 - kappa), y + height),
										 SvgPoint<T>(x + width - rx, y + height));
					generator.LineTo(SvgPoint<T>(x + rx, y + height));
					generator.CubicBezTo(SvgPoint<T>(x + rx * (1 - kappa), y + height),
										 SvgPoint<T>(x, y + height - ry * (1 - kappa)),
										 SvgPoint<T>(x, y + height - ry));
					generator.LineTo(SvgPoint<T>(x, y + ry));
					generator.CubicBezTo(SvgPoint<T>(x, y + ry * (1 - kappa)),
										 SvgPoint<T>(x + rx * (1 - kappa), y),
										 SvgPoint<T>(x + rx, y));
				}

				generator.CommitPath(true);
				return std::move(generator.GetPaths());
			}
			return {};
		}

		explicit SvgRectangle(const XmlMap& properties)
		{
			_x = SvgLength<T>(properties.GetValue("x"));
			_y = SvgLength<T>(properties.GetValue("y"));
			_width = SvgLength<T>(properties.GetValue("width"));
			_height = SvgLength<T>(properties.GetValue("height"));

			{
				auto& value = properties.GetValue("rx");
				if (!value.empty()) _rX = SvgLength<T>(value);
			}

			{
				auto& value = properties.GetValue("ry");
				if (!value.empty()) _rY = SvgLength<T>(value);
			}
		}

	private:
		SvgLength<T> _x;
		SvgLength<T> _y;
		SvgLength<T> _width;
		SvgLength<T> _height;
		std::optional<SvgLength<T>> _rX;
		std::optional<SvgLength<T>> _rY;
	};
} // Elpida

#endif //ELPIDA_SVGRECTANGLE_HPP
