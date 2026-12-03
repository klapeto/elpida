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

#ifndef ELPIDA_SVGCALCULATEDSTROKE_HPP
#define ELPIDA_SVGCALCULATEDSTROKE_HPP

#include <vector>
#include "Elpida/Svg/SvgLineCap.hpp"
#include "Elpida/Svg/SvgLineJoin.hpp"
#include "Elpida/Svg/SvgCalculatedPaint.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"

namespace Elpida
{
	template <typename T>
	class SvgCalculatedStroke : public SvgCalculatedPaint<T>
	{
	public:
		[[nodiscard]]
		const std::vector<T>& GetDashes() const
		{
			return _dashes;
		}

		[[nodiscard]]
		SvgLineJoin GetLineJoin() const
		{
			return _lineJoin;
		}

		[[nodiscard]]
		SvgLineCap GetLineCap() const
		{
			return _lineCap;
		}

		[[nodiscard]]
		T GetDashOffset() const
		{
			return _dashOffset;
		}

		[[nodiscard]]
		T GetWidth() const
		{
			return _width;
		}

		[[nodiscard]]
		T GetMiterLimit() const
		{
			return _miterLimit;
		}

		void Transform(const SvgTransform<T>& transform) override
		{
			SvgCalculatedPaint<T>::Transform(transform);

			auto value = (transform[SvgTransform<T>::A] + transform[SvgTransform<T>::D]) / T(2.0);
			_width *= value;

			for (T& dash : _dashes)
			{
				dash *= value;
			}

			_dashOffset *= value;
		}

		SvgCalculatedStroke(const SvgStroke<T>& stroke,
							const SvgBounds<T>& elementBounds,
							const std::unordered_map<std::string, const SvgElement<T>*>& elementsMap,
							const SvgBaseCalculationContext<T>& calculatingContext)
								:SvgCalculatedPaint<T>(stroke, elementBounds, elementsMap, calculatingContext)
		{
			auto length = calculatingContext.GetViewBox().GetLength();

			for (auto& dash : stroke.GetDashes())
			{
				_dashes.push_back(dash.CalculateValue(calculatingContext, length));
			}

			_width = stroke.GetWidth().CalculateValue(calculatingContext, length);
			_dashOffset = stroke.GetDashOffset().CalculateValue(calculatingContext, length);
			_miterLimit = stroke.GetMiterLimit();
			_lineCap = stroke.GetLineCap();
			_lineJoin = stroke.GetLineJoin();
		}

		SvgCalculatedStroke(const SvgCalculatedStroke&) = default;
		SvgCalculatedStroke& operator=(const SvgCalculatedStroke&) = default;
		SvgCalculatedStroke(SvgCalculatedStroke&&) noexcept = default;
		SvgCalculatedStroke& operator=(SvgCalculatedStroke&&) noexcept = default;
		~SvgCalculatedStroke() override = default;

	private:
		std::vector<T> _dashes;
		SvgLineJoin _lineJoin;
		SvgLineCap _lineCap;
		T _dashOffset;
		T _width;
		T _miterLimit;
	};
} // Svg

#endif //ELPIDA_SVGCALCULATEDSTROKE_HPP
