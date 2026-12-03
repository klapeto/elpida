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
// Created by klapeto on 10/3/2024.
//

#ifndef ELPIDA_SVGCALCULATEDRADIALGRADIENT_HPP
#define ELPIDA_SVGCALCULATEDRADIALGRADIENT_HPP

#include <vector>

#include "Elpida/Svg/SvgGradient.hpp"
#include "Elpida/Svg/SvgCalculatedGradient.hpp"
#include "Elpida/Svg/SvgCircleEquation.hpp"
#include "Elpida/Svg/SvgGradientUnits.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Svg/SvgBounds.hpp"

namespace Elpida
{
	template <typename T>
	class SvgCalculatedRadialGradient : public SvgCalculatedGradient<T>
	{
	public:
		void Transform(const SvgTransform<T>& transform)
		{
			// since this will move the points further we need to perform the inverse transform to move them back to the circle space.
			SvgTransform<T> actualTransform;
			actualTransform.Inverse(transform);

			_transform.Multiply(actualTransform);
		}

		// Inline (in the header) so that the per-sample color lookup inlines into SvgSuperSampler: an out-of-line call
		// returns SvgColor (16 bytes) in xmm0/xmm1 on x86_64 Linux but through memory on Windows, which made this
		// wrapper about twice as expensive there (docs/development/parity-checks.md). always_inline: clang's inlining
		// cost counts those memory copies, so without it the Windows build kept SvgCalculatedPaint's as a call.
		[[gnu::always_inline]] inline SvgColor<T> CalculateColor(const SvgPoint<T>& point) const
		{
			// TODO: Eliminate branch, measure impact
			switch (this->_spreadType)
			{
			case SvgSpreadType::Pad:
				return CalculatePad(point);
			case SvgSpreadType::Reflect:
				return CalculateReflect(point);
			case SvgSpreadType::Repeat:
				return CalculateRepeat(point);
			}
			return {};
		}

		SvgCalculatedRadialGradient(const SvgGradient<T>& gradient,
									const SvgBounds<T>& elementBounds,
									std::vector<SvgCalculatedGradientStop<T>>&& stops,
									const SvgBaseCalculationContext<T>& calculationContext)
			: SvgCalculatedGradient<T>(std::move(stops), gradient.GetSpreadType())
		{
			const auto bounds = gradient.GetUnits() == SvgGradientUnits::User
									? SvgBounds<T>(0.0, 0.0, 1.0, 1.0)
									: elementBounds;
			const auto& [cx, cy, r, fx, fy] = gradient.GetData().radial;

			const auto actualRadius = r.CalculateValue(calculationContext, bounds.GetWidth());
			const auto actualCX = cx.CalculateValue(calculationContext, bounds.GetWidth());
			const auto actualCY = cy.CalculateValue(calculationContext, bounds.GetHeight());

			_circles.reserve(this->_stops.size());
			_inverseCircles.reserve(this->_stops.size());

			for (const auto& stop : this->_stops)
			{
				// calculate the linear interpolation of the radius
				const auto thisRadius = SvgUtilities::Lerp<T>(0, actualRadius, stop.GetOffset());
				const auto thisInverseRadius = SvgUtilities::Lerp<T>(0, actualRadius, 1.0 - stop.GetOffset());

				_circles.emplace_back(SvgPoint<T>(actualCX, actualCY), thisRadius);
				_inverseCircles.emplace_back(SvgPoint<T>(actualCX, actualCY), thisInverseRadius);
			}
			_transform.Inverse(gradient.GetGradientTransform());
			// We will inverse transform the points to calculate the colors.
		}

	private:
		std::vector<SvgCircleEquation<T>> _circles;
		std::vector<SvgCircleEquation<T>> _inverseCircles;
		SvgTransform<T> _transform;

		[[nodiscard]]
		SvgColor<T> CalculatePad(const SvgPoint<T>& point) const
		{
			const SvgCalculatedGradientStop<T>* stopA = nullptr;
			const SvgCalculatedGradientStop<T>* stopB = nullptr;

			const SvgCircleEquation<T>* circleA = nullptr;
			const SvgCircleEquation<T>* circleB = nullptr;

			auto actualPoint = point;
			actualPoint.Transform(_transform); // Transform the point to non transformed cicle space

			auto size = this->_stops.size() - 1;
			for (std::size_t i = 0; i < size; i++)
			{
				stopA = &this->_stops[i];
				circleA = &_circles[i];
				circleB = &_circles[i + 1];

				if (_circles[i + 1].IsPointInside(actualPoint))
				{
					stopB = &this->_stops[i + 1];
					break;
				}
			}

			if (stopA == nullptr)
			{
				auto& firstStop = this->_stops.front();
				return firstStop.GetColor().WithMultipliedAlpha(firstStop.GetOpacity());
			}

			// the point is beyond all stops
			if (stopB == nullptr)
			{
				auto& lastStop = this->_stops.back();
				return lastStop.GetColor().WithMultipliedAlpha(lastStop.GetOpacity());
			}

			return CalculateColorFromStops(actualPoint, *stopA, *stopB, *circleA, *circleB);
		}

		[[nodiscard]]
		SvgColor<T> CalculateRepeat(const SvgPoint<T>& point) const
		{
			auto actualPoint = point;
			actualPoint.Transform(_transform); // Transform the point to non transformed cicle space

			auto& lastCircle = _circles.back();
			const auto distanceFromPoint = lastCircle.GetCenter().GetDistance(actualPoint);

			auto circles = _circles; //copy
			if (distanceFromPoint > lastCircle.GetRadius())
			{
				const int ratio = distanceFromPoint / lastCircle.GetRadius();
				const auto rXToAdd = lastCircle.GetRadius() * T(ratio);
				for (auto& circle : circles)
				{
					circle.ScaleBy(rXToAdd);
				}
			}

			const SvgCalculatedGradientStop<T>* stopA = nullptr;
			const SvgCalculatedGradientStop<T>* stopB = nullptr;

			const SvgCircleEquation<T>* circleA = nullptr;
			const SvgCircleEquation<T>* circleB = nullptr;

			auto size = this->_stops.size() - 1;
			for (std::size_t i = 0; i < size; i++)
			{
				stopA = &this->_stops[i];
				circleA = &circles[i];
				circleB = &circles[i + 1];

				if (circles[i + 1].IsPointInside(actualPoint))
				{
					stopB = &this->_stops[i + 1];
					break;
				}
			}

			return CalculateColorFromStops(actualPoint, *stopA, *stopB, *circleA, *circleB);
		}

		[[nodiscard]]
		static SvgColor<T> CalculateColorFromStops(const SvgPoint<T>& actualPoint,
												   const SvgCalculatedGradientStop<T>& stopA,
												   const SvgCalculatedGradientStop<T>& stopB,
												   const SvgCircleEquation<T>& circleA,
												   const SvgCircleEquation<T>& circleB)
		{
			const auto distanceFromA = circleA.GetCenter().GetDistance(actualPoint);

			const auto stopDistance = circleB.GetRadius() - circleA.GetRadius();
			const auto distanceDifference = circleB.GetRadius() - distanceFromA;

			const auto ratio = distanceDifference / stopDistance;

			return SvgCalculatedGradient<T>::InterpolateColor(stopA, stopB, ratio);
		}

		[[nodiscard]]
		SvgColor<T> CalculateReflect(const SvgPoint<T>& point) const
		{
			auto actualPoint = point;
			actualPoint.Transform(_transform); // Transform the point to non transformed cicle space

			auto& lastCircle = _circles.back();
			const auto distanceFromPoint = lastCircle.GetCenter().GetDistance(actualPoint);

			bool inverted = false;
			std::vector<SvgCircleEquation<T>> circles; //copy
			if (distanceFromPoint > lastCircle.GetRadius())
			{
				const int ratio = distanceFromPoint / lastCircle.GetRadius();
				const auto rXToAdd = lastCircle.GetRadius() * T(ratio);

				inverted = ratio % 2 != 0;
				circles = inverted ? _inverseCircles : _circles;

				for (auto& circle : circles)
				{
					circle.ScaleBy(rXToAdd);
				}
			}
			else
			{
				circles = _circles;
			}

			const SvgCalculatedGradientStop<T>* stopA = nullptr;
			const SvgCalculatedGradientStop<T>* stopB = nullptr;

			const SvgCircleEquation<T>* circleA = nullptr;
			const SvgCircleEquation<T>* circleB = nullptr;

			if (inverted)
			{
				auto size = this->_stops.size() - 1;
				for (std::size_t i = size; i > 0; i--)
				{
					stopA = &this->_stops[i];
					circleA = &circles[i];
					circleB = &circles[i - 1];

					if (circles[i - 1].IsPointInside(actualPoint))
					{
						stopB = &this->_stops[i - 1];
						break;
					}
				}
			}
			else
			{
				auto size = this->_stops.size() - 1;
				for (std::size_t i = 0; i < size; i++)
				{
					stopA = &this->_stops[i];
					circleA = &circles[i];
					circleB = &circles[i + 1];

					if (circles[i + 1].IsPointInside(actualPoint))
					{
						stopB = &this->_stops[i + 1];
						break;
					}
				}
			}

			return CalculateColorFromStops(actualPoint, *stopA, *stopB, *circleA, *circleB);
		}
	};
} // Elpida

#endif //ELPIDA_SVGCALCULATEDRADIALGRADIENT_HPP
