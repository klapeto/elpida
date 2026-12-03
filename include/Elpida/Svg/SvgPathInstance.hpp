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
// Created by klapeto on 3/1/2024.
//

#ifndef ELPIDA_SVG_SVGPATHINSTANCE_HPP
#define ELPIDA_SVG_SVGPATHINSTANCE_HPP

#include <vector>

#include "Elpida/Svg/SvgBounds.hpp"
#include "Elpida/Svg/SvgPoint.hpp"
#include "Elpida/Svg/SvgCubicBezierCurve.hpp"

namespace Elpida
{

	template<typename T>
	class SvgPathInstance
	{
	public:
		[[nodiscard]]
		const std::vector<SvgCubicBezierCurve<T>>& GetCurves() const
		{
			return _curves;
		}

		[[nodiscard]]
		const SvgBounds<T>& GetBounds() const
		{
			return _bounds;
		}

		[[nodiscard]]
		bool IsClosed() const
		{
			return _closed;
		}

		[[nodiscard]]
		const SvgPoint<T>& GetStartPoint() const
		{
			return _startPoint;
		}

		void Transform(const SvgTransform<T>& transform)
		{
			_startPoint.Transform(transform);

			for (auto& curve : _curves)
			{
				curve.Transform(transform);
			}
			ReCalculateBounds();
		}

		SvgPathInstance(const SvgPoint<T>& startPoint, std::vector<SvgCubicBezierCurve<T>>&& curves, bool closed)
			: _startPoint(startPoint),
			  _curves(std::move(curves)),
			  _closed(closed)
		{
			ReCalculateBounds();
		}
	private:
		SvgPoint<T> _startPoint;
		std::vector<SvgCubicBezierCurve<T>> _curves;
		SvgBounds<T> _bounds;
		bool _closed;

		static T EvaluateBezier(T t, T p0, T p1, T p2, T p3)
		{
			const T it = T(1.0) - t;
			return it * it * it * p0 + T(3.0) * it * it * t * p1 + T(3.0) * it * t * t * p2 + t * t * t * p3;
		}

		static void AddBezierPoints(T aX, T bX, T cX, T dX, T& boundMin, T& boundMax)
		{
			const auto a = T(-3.0) * aX + T(9.0) * bX - T(9.0) * cX + T(3.0) * dX;
			const auto b = T(6.0) * aX - T(12.0) * bX + T(6.0) * cX;
			const auto c = T(3.0) * bX - T(3.0) * aX;
			std::size_t count = 0;

			T roots[2];

			constexpr auto epsilon = std::numeric_limits<T>::epsilon();

			if (std::abs(a) < epsilon)
			{
				if (std::abs(b) > epsilon)
				{
					const auto t = -c / b;
					if (t > epsilon && t < 1.0 - epsilon)
					{
						roots[count++] = t;
					}
				}
			}
			else
			{
				const auto b2ac = b * b - T(4.0) * c * a;
				if (b2ac > epsilon)
				{
					auto t = (-b + std::sqrt(b2ac)) / (T(2.0) * a);
					if (t > epsilon && t < 1.0 - epsilon)
					{
						roots[count++] = t;
					}
					t = (-b - std::sqrt(b2ac)) / (T(2.0) * a);
					if (t > epsilon && t < 1.0 - epsilon)
					{
						roots[count++] = t;
					}
				}
			}
			for (std::size_t j = 0; j < count; j++)
			{
				const auto v = EvaluateBezier(roots[j], aX, bX, cX, dX);
				boundMin = std::min(boundMin, v);
				boundMax = std::max(boundMax, v);
			}

		}
		static SvgBounds<T> CalculateBounds(const SvgPoint<T>& a, const SvgPoint<T>& b, const SvgPoint<T>& c, const SvgPoint<T>& d)
		{
			// Start the bounding box by end points
			SvgBounds<T> bounds(a, d);

			// Bezier curve fits inside the convex hull of it's control points.
			// If control points are inside the bounds, we're done.
			if (bounds.Contains(b) && bounds.Contains(c))
			{
				return bounds;
			}

			T minX = bounds.GetMinX();
			T minY = bounds.GetMinY();
			T maxX = bounds.GetMaxX();
			T maxY = bounds.GetMaxY();
			// Add bezier curve inflection points in X and Y.
			AddBezierPoints(a.GetX(), b.GetX(), c.GetX(), d.GetX(), minX, maxX);
			AddBezierPoints(a.GetY(), b.GetY(), c.GetY(), d.GetY(), minY, maxY);

			return { minX, minY, maxX, maxY };
		}

		void ReCalculateBounds()
		{
			const auto* currentCurve = &_curves.front();

			_bounds = CalculateBounds(_startPoint, currentCurve->GetStartControl(), currentCurve->GetEndControl(),
					currentCurve->GetEnd());
			for (std::size_t i = 1; i < _curves.size() - 1; ++i)
			{
				auto& curve = _curves[i];
				_bounds.Merge(CalculateBounds(currentCurve->GetEnd(),
						curve.GetStartControl(),
						curve.GetEndControl(),
						curve.GetEnd()));
				currentCurve = &curve;
			}
		}
	};

} // Elpida

#endif //ELPIDA_SVG_SVGPATHINSTANCE_HPP
