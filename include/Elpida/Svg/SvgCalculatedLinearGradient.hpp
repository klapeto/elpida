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

#ifndef ELPIDA_SVGCALCULATEDLINEARGRADIENT_HPP
#define ELPIDA_SVGCALCULATEDLINEARGRADIENT_HPP

#include <vector>

#include "Elpida/Svg/SvgBounds.hpp"
#include "Elpida/Svg/SvgGradient.hpp"
#include "Elpida/Svg/SvgLinearEquation.hpp"
#include "Elpida/Svg/SvgCalculatedGradientStop.hpp"
#include "Elpida/Svg/SvgCalculatedGradient.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"

namespace Elpida
{
	template <typename T>
	class SvgCalculatedLinearGradient : public SvgCalculatedGradient<T>
	{
	public:
		void Transform(const SvgTransform<T>& transform)
		{
			// since this will move the points further we need to perform the inverse transform to move them back to the circle space.
			SvgTransform<T> actualTransform;
			actualTransform.Inverse(transform);

			_transform.Multiply(actualTransform);
		}

		[[gnu::always_inline]]
		inline SvgColor<T> CalculateColor(const SvgPoint<T>& point) const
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
			default:
				return CalculatePad(point);
			}
		}

		SvgCalculatedLinearGradient(const SvgGradient<T>& gradient,
									const SvgBounds<T>& elementBounds,
									std::vector<SvgCalculatedGradientStop<T>>&& stops,
									const SvgBaseCalculationContext<T>& calculationContext)
			:	SvgCalculatedGradient<T>(std::move(stops), gradient.GetSpreadType())
		{
			const auto bounds = gradient.GetUnits() == SvgGradientUnits::User
								? SvgBounds<T>(0.0, 0.0, 1.0, 1.0)
								: elementBounds;
			auto& data = gradient.GetData().linear;
			auto gradientPointA = SvgPoint<T>(
					data.x1.CalculateValue(calculationContext, bounds.GetWidth()),
					data.y1.CalculateValue(calculationContext, bounds.GetHeight())
			);

			auto gradientPointB = SvgPoint<T>(
					data.x2.CalculateValue(calculationContext, bounds.GetWidth()),
					data.y2.CalculateValue(calculationContext, bounds.GetHeight())
			);

			_equation = SvgLinearEquation<T>(gradientPointA, gradientPointB);
			_length = gradientPointA.GetDistance(gradientPointB);

			_stopNormals.reserve(this->_stops.size());

			_stopNormals.push_back(_equation.GetANormal());

			auto size = this->_stops.size() - 1;
			for (std::size_t i = 1; i < size; ++i)
			{
				auto& stop = this->_stops[i];

				// calculate the linear interpolation (where x,y exactly lies between the points)
				const auto x = SvgUtilities::Lerp(gradientPointA.GetX(), gradientPointB.GetX(), stop.GetOffset());
				const auto y = SvgUtilities::Lerp(gradientPointA.GetY(), gradientPointB.GetY(), stop.GetOffset());

				_stopNormals.push_back(SvgLinearEquation<T>(gradientPointA, SvgPoint<T>(x, y)).GetBNormal());
			}

			_stopNormals.push_back(_equation.GetBNormal());
			_transform.Inverse(gradient.GetGradientTransform());
		}

	private:
		SvgLinearEquation<T> _equation;
		std::vector<SvgLinearEquation<T>> _stopNormals;
		SvgTransform<T> _transform;
		T _length;

		[[nodiscard]]
		SvgColor<T> CalculatePad(const SvgPoint<T>& point) const
		{
			const SvgCalculatedGradientStop<T>* stopA = nullptr;
			const SvgCalculatedGradientStop<T>* stopB = nullptr;
			const SvgLinearEquation<T>* normalA = nullptr;
			const SvgLinearEquation<T>* normalB = nullptr;

			auto actualPoint = point;
			actualPoint.Transform(_transform); // Transform the point to non transformed cicle space

			const auto size = this->_stops.size() - 1;
			for (std::size_t i = 0; i < size; i++)
			{
				normalA = &_stopNormals[i];
				normalB = &_stopNormals[i + 1];

				if (normalA->IsPointBehindLine(actualPoint, _equation.GetDirection()))
				{
					break;
				}

				stopA = &this->_stops[i];

				if (normalB->IsPointBehindLine(actualPoint, _equation.GetDirection()))
				{
					stopB = &this->_stops[i + 1];
					break;
				}
			}

			// the point is not before any stop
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

			return CalculateColor(actualPoint, *stopA, *normalA, *stopB, *normalB);
		}

		[[nodiscard]]
		SvgColor<T> CalculateRepeat(const SvgPoint<T>& point) const
		{
			auto actualPoint = point;
			actualPoint.Transform(_transform); // Transform the point to non transformed circle space

			auto stopNormals = _stopNormals; // copy

			SvgTransform<T> transform;

			const auto distanceFromA = stopNormals.front().GetDistanceFromPoint(actualPoint);
			const auto distanceFromB = stopNormals.back().GetDistanceFromPoint(actualPoint);
			const auto stopDistance = _length;

			if (distanceFromA > stopDistance || distanceFromB > stopDistance)
			{
				if (distanceFromA < distanceFromB)
				{
					const int ratio = 1 + distanceFromA / stopDistance;
					const auto delta = _equation.GetP2() - _equation.GetP1();
					transform.SetTranslation(-(delta.GetX() * T(ratio)), -(delta.GetY() * T(ratio)));
				}
				else
				{
					const int ratio = 1 + distanceFromB / stopDistance;
					const auto delta = _equation.GetP2() - _equation.GetP1();
					transform.SetTranslation(delta.GetX() * T(ratio), delta.GetY() * T(ratio));
				}
			}

			for (auto& normal : stopNormals)
			{
				normal.Transform(transform);
			}

			const SvgCalculatedGradientStop<T>* stopA = nullptr;
			const SvgCalculatedGradientStop<T>* stopB = nullptr;
			const SvgLinearEquation<T>* normalA = nullptr;
			const SvgLinearEquation<T>* normalB = nullptr;

			auto size = this->_stops.size() - 1;
			for (std::size_t i = 0; i < size; i++)
			{
				normalA = &stopNormals[i];
				normalB = &stopNormals[i + 1];

				stopA = &this->_stops[i];

				if (normalB->IsPointBehindLine(actualPoint, _equation.GetDirection()))
				{
					stopB = &this->_stops[i + 1];
					break;
				}
			}

			return CalculateColor(actualPoint, *stopA, *normalA, *stopB, *normalB);
		}

		[[nodiscard]]
		SvgColor<T> CalculateReflect(const SvgPoint<T>& point) const
		{
			auto actualPoint = point;
			actualPoint.Transform(_transform); // Transform the point to non transformed circle space

			auto stopNormals = _stopNormals; // copy

			SvgTransform<T> transform;

			const auto distanceA = stopNormals.front().GetDistanceFromPoint(actualPoint);
			const auto distanceB = stopNormals.back().GetDistanceFromPoint(actualPoint);
			const auto distance = _equation.GetP1().GetDistance(_equation.GetP2());

			bool inverse = false;
			if (distanceA > distance || distanceB > distance)
			{
				if (distanceA < distanceB)
				{
					const int ratio = 1 + distanceA / distance;
					inverse = ratio % 2 != 0;
					const auto delta = _equation.GetP2() - _equation.GetP1();
					transform.SetTranslation(-(delta.GetX() * T(ratio)), -(delta.GetY() * T(ratio)));
				}
				else
				{
					const int ratio = 1 + distanceB / distance;
					const auto delta = _equation.GetP2() - _equation.GetP1();
					inverse = ratio % 2 != 0;
					transform.SetTranslation(delta.GetX() * T(ratio), delta.GetY() * T(ratio));
				}
			}

			auto direction = _equation.GetDirection();
			if (inverse)
			{
				SvgTransform<T> flip;
				auto dx = -std::min(_equation.GetP1().GetX(), _equation.GetP2().GetX()) - std::abs(
					_equation.GetP1().GetX() - _equation.GetP2().GetX()) / T(2.0);
				auto dy = -std::min(_equation.GetP1().GetY(), _equation.GetP2().GetY()) - std::abs(
					_equation.GetP1().GetY() - _equation.GetP2().GetY()) / T(2.0);

				// we need to move the gradient bound box to the center of the axis system
				// before rotate and move it back
				flip.Translate(dx, dy)
					.RotateDegrees(180)
					.Translate(-dx, -dy);

				//equation.Transform(flip);
				direction = -direction;
				transform.Multiply(flip);
			}

			for (auto& normal : stopNormals)
			{
				normal.Transform(transform);
			}

			const SvgCalculatedGradientStop<T>* stopA = nullptr;
			const SvgCalculatedGradientStop<T>* stopB = nullptr;
			const SvgLinearEquation<T>* normalA = nullptr;
			const SvgLinearEquation<T>* normalB = nullptr;

			auto size = this->_stops.size() - 1;
			for (std::size_t i = 0; i < size; i++)
			{
				normalA = &stopNormals[i];
				normalB = &stopNormals[i + 1];

				stopA = &this->_stops[i];

				if (normalB->IsPointBehindLine(actualPoint, direction))
				{
					stopB = &this->_stops[i + 1];
					break;
				}
			}

			return CalculateColor(actualPoint, *stopA, *normalA, *stopB, *normalB);
		}

		[[nodiscard]]
		SvgColor<T> CalculateColor(const SvgPoint<T>& point,
								   const SvgCalculatedGradientStop<T>& stopA,
								   const SvgLinearEquation<T>& normalA,
								   const SvgCalculatedGradientStop<T>& stopB,
								   const SvgLinearEquation<T>& normalB) const
		{
			const auto perpendicularEquation = _equation.GetPerpendicularEquationFromPoint(point);

			const auto distanceFromB = normalB.GetP1().GetDistance(perpendicularEquation.GetP2());
			const auto stopDistance = normalB.GetP1().GetDistance(normalA.GetP1());
			const auto ratio = distanceFromB > stopDistance
								   ? stopDistance / distanceFromB
								   : distanceFromB / stopDistance;

			return SvgCalculatedGradient<T>::InterpolateColor(stopA, stopB, ratio);
		}
	};
} // Elpida

#endif //ELPIDA_SVGCALCULATEDLINEARGRADIENT_HPP
