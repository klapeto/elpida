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
// Created by klapeto on 27/1/2024.
//

#ifndef ELPIDA_SVG_SVGRASTERIZERPAINT_HPP
#define ELPIDA_SVG_SVGRASTERIZERPAINT_HPP

#include <variant>
#include <vector>

#include "SvgSvgElement.hpp"
#include "Elpida/Svg/SvgColor.hpp"
#include "Elpida/Svg/SvgEllipseEquation.hpp"
#include "Elpida/Svg/SvgCalculatedGradientStop.hpp"
#include "Elpida/Svg/SvgGradientType.hpp"
#include "Elpida/Svg/SvgCalculatedLinearGradient.hpp"
#include "Elpida/Svg/SvgCalculatedRadialGradient.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"

namespace Elpida
{
	template <typename T>
	class SvgCalculatedPaint
	{
	public:
		// Inline (in the header) so that the per-sample color lookup inlines into SvgSuperSampler: an out-of-line call
		// returns SvgColor (16 bytes) in xmm0/xmm1 on x86_64 Linux but through memory on Windows, which made this
		// wrapper about twice as expensive there (docs/development/parity-checks.md). always_inline: clang's inlining
		// cost counts those memory copies, so without it the Windows build kept SvgCalculatedPaint's as a call.
		[[gnu::always_inline]] inline SvgColor<T> CalculateColor(const SvgPoint<T>& point) const
		{
			if (_color)
			{
				return std::get<SvgColor<T>>(_state);
			}

			// TODO: Create a delegate: Measure impact
			if (_gradientType == SvgGradientType::Linear)
			{
				return std::get<SvgCalculatedLinearGradient<T>>(_state).CalculateColor(point);
			}
			else
			{
				return std::get<SvgCalculatedRadialGradient<T>>(_state).CalculateColor(point);
			}
		}

		virtual void Transform(const SvgTransform<T>& transform)
		{
			if (_color) return;

			if (_gradientType == SvgGradientType::Linear)
			{
				std::get<SvgCalculatedLinearGradient<T>>(_state).Transform(transform);
			}
			else
			{
				std::get<SvgCalculatedRadialGradient<T>>(_state).Transform(transform);
			}
		}

		[[nodiscard]]
		bool IsSolidColor() const
		{
			return _color;
		}

		[[nodiscard]]
		T Opacity() const
		{
			return _opacity;
		}

		SvgCalculatedPaint()
			: _gradientType(SvgGradientType::Linear), _color(true), _opacity(1.0)
		{
		}

		explicit SvgCalculatedPaint(const SvgPaint<T>& paint,
									const SvgBounds<T>& elementBounds,
									const std::unordered_map<std::string, const SvgElement<T>*>& elementsMap,
									const SvgBaseCalculationContext<T>& calculationContext)
			: _state(SvgColor<T>::Black()), _gradientType(SvgGradientType::Linear), _color(true)
		{
			if (paint.GetGradientId().empty())
			{
				AsColor(paint);
			}
			else
			{
				AsGradient(paint, elementBounds, elementsMap, calculationContext);
			}
			_opacity = paint.GetOpacity();
		}

		SvgCalculatedPaint(const SvgCalculatedPaint&) = default;
		SvgCalculatedPaint& operator=(const SvgCalculatedPaint&) = default;
		SvgCalculatedPaint(SvgCalculatedPaint&&) noexcept = default;
		SvgCalculatedPaint& operator=(SvgCalculatedPaint&&) noexcept = default;
		virtual ~SvgCalculatedPaint() = default;

	private:
		std::variant<SvgColor<T>, SvgCalculatedLinearGradient<T>, SvgCalculatedRadialGradient<T>> _state;
		SvgGradientType _gradientType;
		bool _color;
		T _opacity;

		void AsGradient(const SvgPaint<T>& paint, const SvgBounds<T>& elementBounds, const std::unordered_map<std::string, const SvgElement<T>*>& elementsMap,
						const SvgBaseCalculationContext<T>& calculationContext)
		{
			const SvgGradient<T>* gradient;
			const SvgGradient<T>* stopsGradient;
			GetGradients(elementsMap, paint, &gradient, &stopsGradient);

			if (gradient == nullptr || stopsGradient == nullptr) return;

			_color = false;
			_gradientType = gradient->GetType();

			if (_gradientType == SvgGradientType::Linear)
			{
				_state = SvgCalculatedLinearGradient(*gradient, elementBounds,
													 CalculateStops(*stopsGradient, calculationContext),
													 calculationContext);
			}
			else
			{
				_state = SvgCalculatedRadialGradient(*gradient, elementBounds,
													 CalculateStops(*stopsGradient, calculationContext),
													 calculationContext);
			}
		}

		void AsColor(const SvgPaint<T>& paint)
		{
			_state = paint.GetColor();
		}

		static void GetGradients(const std::unordered_map<std::string, const SvgElement<T>*>& elementsMap,
								 const SvgPaint<T>& paint,
								 const SvgGradient<T>** gradient,
								 const SvgGradient<T>** gradientStops)
		{
			const auto gradientId = paint.GetGradientId().substr(1); //ignore the '#'
			const auto gradientItr = elementsMap.find(gradientId);

			*gradientStops = nullptr;
			*gradient = nullptr;

			if (gradientItr != elementsMap.end() && gradientItr->second->GetType() == SvgElementType::Gradient)
			{
				*gradient = &std::get<SvgGradient<T>>(gradientItr->second->GetImplementation());

				auto gradientStopsItr = gradientItr;
				if ((*gradient)->GetStops().empty())
				{
					auto& ref = (*gradient)->GetHref();
					if (!ref.empty())
					{
						gradientStopsItr = elementsMap.find(ref.substr(1));
						if (gradientStopsItr == elementsMap.end())
						{
							return;
						}
					}
				}
				*gradientStops = &std::get<SvgGradient<T>>(gradientStopsItr->second->GetImplementation());
			}
		}

		static std::vector<SvgCalculatedGradientStop<T>> CalculateStops(const SvgGradient<T>& gradientStops,
																		const SvgBaseCalculationContext<T>&
																		calculationContext)
		{
			std::vector<SvgCalculatedGradientStop<T>> calculatedStops;
			calculatedStops.reserve(gradientStops.GetStops().size());

			for (auto& stop : gradientStops.GetStops())
			{
				calculatedStops.emplace_back(stop.GetColor(),
											 stop.GetOffset().CalculateValue(calculationContext, 1.0),
											 stop.GetGradientOpacity().CalculateValue(calculationContext, 1.0));
			}

			return calculatedStops;
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGRASTERIZERPAINT_HPP
