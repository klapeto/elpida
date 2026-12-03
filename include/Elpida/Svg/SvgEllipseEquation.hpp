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
// Created by klapeto on 18/2/2024.
//

#ifndef ELPIDA_SVG_SVGELLIPSE_HPP
#define ELPIDA_SVG_SVGELLIPSE_HPP


#include "Elpida/Svg/SvgLinearEquation.hpp"
#include "Elpida/Svg/SvgPoint.hpp"

namespace Elpida
{
	template<typename T>
	class SvgEllipseEquation
	{
	public:
		[[nodiscard]]
		const SvgPoint<T>& GetCenter() const
		{
			return _center;
		}

		[[nodiscard]]
		const SvgPoint<T>& GetTopPoint() const
		{
			return _topPoint;
		}

		[[nodiscard]]
		const SvgPoint<T>& GetRightPoint() const
		{
			return _rightPoint;
		}

		void Expand(const T rX, const T rY, T angle)
		{
			// the angle of the top point is the angle of the right point + 90 degrees
			_topPoint += SvgPoint<T>(rY * std::cos(angle + SvgUtilities::Pi / 2), rY * std::sin(angle + SvgUtilities::Pi / 2));
			_rightPoint -= SvgPoint<T>(rX * std::cos(angle), rX * std::sin(angle));
			Recalculate();
		}

		[[nodiscard]]
		T GetAngle() const
		{
			return _angle;
		}

		[[nodiscard]]
		T GetA() const
		{
			return _a;
		}

		[[nodiscard]]
		T GetB() const
		{
			return _b;
		}

		[[nodiscard]]
		SvgPoint<T> CalculateClosestPoint(const SvgPoint<T>& point) const
		{
			// See http://quickcalcbasic.com/ellipse%20line%20intersection.pdf

			if (_a == 0 || _b == 0)
			{
				return _center;
			}

			SvgLinearEquation<T> equation(_center, point);

			auto n2 = _b * _b;
			auto h2 = _a * _a;

			auto cosA = _cosA;
			auto sinA = _sinA;

			auto cosA2 = cosA * cosA;
			auto sinA2 = sinA * sinA;

			if (equation.GetDirection().GetX() == 0)
			{
				return CalculateClosestPointVertical(point, n2, h2, cosA, sinA, cosA2, sinA2);
			}

			if (equation.GetDirection().GetY() == 0)
			{
				return CalculateClosestPointHorizontal(point, n2, h2, cosA, sinA, cosA2, sinA2);
			}

			auto m = equation.GetA();
			auto m2 = m * m;

			// translafe b1 to the off centered ellipse
			auto b1 = equation.GetB() + equation.GetA() * _center.GetX() - _center.GetY();
			auto b12 = b1 * b1;

			auto a = n2 * (cosA2 + (2 * m * cosA * sinA) + m2 * sinA2) + h2 * (m2 * cosA2 - (2 * m * cosA * sinA) +
				sinA2);
			auto b = (2 * n2 * b1) * (cosA * sinA + m * sinA2) + 2 * h2 * b1 * (m * cosA2 - cosA * sinA);
			auto c = b12 * (n2 * sinA2 + h2 * cosA2) - (h2 * n2);

			// Is directly at the elipsis
			if (a == 0.0)
			{
				return point;
			}

			T x1, x2;
			CalculateRoots(a, b, c, x1, x2);

			// revert translating
			x1 += _center.GetX();
			x2 += _center.GetX();
			auto y1 = equation.CalculateY(x1);
			auto y2 = equation.CalculateY(x2);

			return std::abs(point.GetX() - x1) > std::abs(point.GetX() - x2) ? SvgPoint<T>(x2, y2) : SvgPoint<T>(x1, y1);
		}

		void Transform(const SvgTransform<T>& transform)
		{
			_topPoint.Transform(transform);
			_rightPoint.Transform(transform);
			_center.Transform(transform);

			Recalculate();
		}

		[[nodiscard]]
		bool IsPointInside(const SvgPoint<T>& point) const
		{
			return CalculateNormalDistance(point) <= 1.0;
		}

		[[nodiscard]]
		T CalculateNormalDistance(const SvgPoint<T>& point) const
		{
			if (_b == 0.0 || _a == 0.0) return point.GetDistance(_center);
			auto delta = point - _center;

			auto d1 = delta.GetX() * _cosA + delta.GetY() * _sinA;
			d1 = d1 * d1;

			auto d2 = delta.GetX() * _sinA - delta.GetY() * _cosA;
			d2 = d2 * d2;

			return (d1 / (_a * _a)) + (d2 / (_b * _b));
		}

		SvgEllipseEquation(const T cX, const T cY, const T rX, const T rY)
		{
			_center = SvgPoint<T>(cX, cY);
			_rightPoint = SvgPoint<T>(cX + rX, cY);
			_topPoint = SvgPoint<T>(cX, cY - rY);
			Recalculate();
		}

		SvgEllipseEquation(const SvgPoint<T>& center, const SvgPoint<T>& top, const SvgPoint<T>& right)
		{
			_center = center;
			_rightPoint = right;
			_topPoint = top;
			Recalculate();
		}

	private:
		SvgPoint<T> _center;
		SvgPoint<T> _rightPoint;
		SvgPoint<T> _topPoint;
		T _angle;
		T _a;
		T _b;
		T _sinA;
		T _cosA;

		[[nodiscard]]
		SvgPoint<T> CalculateClosestPointVertical(const SvgPoint<T>& point, T n2, T h2, T cosA, T sinA,
		                                       T cosA2, T sinA2) const
		{
			auto x = point.GetX() - _center.GetX();

			auto a = n2 * sinA2 + h2 * cosA2;
			auto b = 2 * x * cosA * sinA * (n2 - h2);
			auto c = x * x * (n2 * cosA2 + h2 * sinA2) - h2 * n2;

			T y1, y2;
			CalculateRoots(a, b, c, y1, y2);

			// revert translating
			y1 += _center.GetY();
			y2 += _center.GetY();

			return std::abs(point.GetY() - y1) > std::abs(point.GetY() - y2)
				       ? SvgPoint<T>(point.GetX(), y2)
				       : SvgPoint<T>(point.GetX(), y1);
		}

		[[nodiscard]]
		SvgPoint<T> CalculateClosestPointHorizontal(const SvgPoint<T>& point, T n2, T h2, T cosA, T sinA,
		                                         T cosA2, T sinA2) const
		{
			auto y = point.GetY() - _center.GetY();
			auto a = n2 * cosA2 + h2 * sinA2;
			auto b = 2 * y * cosA * sinA * (n2 - h2);
			auto c = y * y * (n2 * sinA2 + h2 * cosA2) - h2 * n2;

			T x1, x2;
			CalculateRoots(a, b, c, x1, x2);

			x1 += _center.GetY();
			x2 += _center.GetY();

			return std::abs(point.GetX() - x1) > std::abs(point.GetX() - x2)
				       ? SvgPoint<T>(x2, point.GetY())
				       : SvgPoint<T>(x1, point.GetY());
		}

		static void CalculateRoots(const T a, const T b, const T c, T& r1, T& r2)
		{
			if (a == 0.0)
			{
				// first class?
				if (b == 0.0)
				{
					// not even first class
					r1 = c;
					r2 = c;
					return;
				}
				r1 = -c / b;
				r2 = r1;
				return;
			}
			auto delta = b * b - 4 * a * c;

			auto sqr = std::sqrt(delta);
			r1 = (-b + sqr) / (2 * a);
			r2 = (-b - sqr) / (2 * a);
		}

		void Recalculate()
		{
			_a = _center.GetDistance(_rightPoint);
			_b = _center.GetDistance(_topPoint);

			auto delta = _center - _rightPoint;
			_angle = std::atan2(delta.GetY(), delta.GetX());
			_sinA = std::sin(_angle);
			_cosA = std::cos(_angle);
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGELLIPSE_HPP
