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
// Created by klapeto on 7/12/2023.
//

#ifndef ELPIDA_SVG_SVGBOUNDS_HPP
#define ELPIDA_SVG_SVGBOUNDS_HPP

#include "Elpida/Svg/SvgPoint.hpp"

namespace Elpida
{
	template <typename T>
	class SvgBounds
	{
	public:
		[[nodiscard]]
		bool Contains(const SvgPoint<T>& point) const
		{
			return point.GetX() >= _min.GetX() && point.GetX() <= _max.GetX() && point.GetY() >= _min.GetY() &&
				point.GetY() <= _max.GetY();
		}

		[[nodiscard]]
		bool Intersects(const SvgBounds& other) const
		{
			return (other.GetMinX() < GetMaxX()) && (GetMinX() < other.GetMaxX()) &&
				(other.GetMinY() < GetMaxY()) && (GetMinY() < other.GetMaxY());
		}

		[[nodiscard]]
		bool IntersectsLine(const SvgPoint<T>& a, const SvgPoint<T>& b) const
		{
			const auto x1 = a.GetX();
			const auto x2 = b.GetX();
			const auto y1 = a.GetY();
			const auto y2 = b.GetY();
			const auto minX = GetMinX();
			const auto minY = GetMinY();
			const auto maxX = GetMaxX();
			const auto maxY = GetMaxY();

			if ((x1 <= minX && x2 <= minX) || (y1 <= minY && y2 <= minY) || (x1 >= maxX && x2 >= maxX) || (y1 >= maxY &&
				y2 >= maxY))
				return false;

			const T m = (y2 - y1) / (x2 - x1);

			T y = m * (minX - x1) + y1;
			if (y > minY && y < maxY) return true;

			y = m * (maxX - x1) + y1;
			if (y > minY && y < maxY) return true;

			T x = (minY - y1) / m + x1;
			if (x > minX && x < maxX) return true;

			x = (maxY - y1) / m + x1;
			if (x > minX && x < maxX) return true;

			return false;
		}

		[[nodiscard]]
		bool Contains(const SvgBounds& other) const
		{
			return (GetMinX() <= other.GetMinX()) && (other.GetMaxX() <= GetMaxX()) &&
				(GetMinY() <= other.GetMinY()) && (other.GetMaxY() <= GetMaxY());
		}

		[[nodiscard]]
		T GetMinX() const
		{
			return _min.GetX();
		}

		[[nodiscard]]
		T GetMinY() const
		{
			return _min.GetY();
		}

		[[nodiscard]]
		T GetMaxX() const
		{
			return _max.GetX();
		}

		[[nodiscard]]
		T GetMaxY() const
		{
			return _max.GetY();
		}

		[[nodiscard]]
		T GetWidth() const
		{
			return _max.GetX() - _min.GetX();
		}

		[[nodiscard]]
		T GetHeight() const
		{
			return _max.GetY() - _min.GetY();
		}

		void Merge(const SvgBounds& other)
		{
			_min.ToMin(other._min);
			_max.ToMax(other._max);
		}

		static SvgBounds CreateMinimum()
		{
			return {
				std::numeric_limits<T>::max(),
				std::numeric_limits<T>::max(),
				std::numeric_limits<T>::lowest(),
				std::numeric_limits<T>::lowest()
			};
		}

		SvgBounds() = default;

		explicit SvgBounds(const SvgPoint<T>& a)
			: _min(a), _max(a)
		{
		}

		SvgBounds(const SvgPoint<T>& a, const SvgPoint<T>& b)
			: SvgBounds(a)
		{
			_min.ToMin(b);
			_max.ToMax(b);
		}

		SvgBounds(T minX, T minY, T maxX, T maxY)
			: _min(minX, minY), _max(maxX, maxY)
		{
		}

		~SvgBounds() = default;

	private:
		SvgPoint<T> _min;
		SvgPoint<T> _max;
	};
} // Elpida

#endif //ELPIDA_SVG_SVGBOUNDS_HPP
