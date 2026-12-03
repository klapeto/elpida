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

#ifndef ELPIDA_SVGSUPERSAMPLER_HPP
#define ELPIDA_SVGSUPERSAMPLER_HPP

#include <random>
#include <vector>

#include "Elpida/Svg/SvgColor.hpp"
#include "Elpida/Svg/SvgFillRule.hpp"
#include "Elpida/Svg/SvgPoint.hpp"
#include "Elpida/Svg/SvgEdge.hpp"
#include "Elpida/Svg/SvgCalculatedPaint.hpp"
#include "Elpida/Svg/SvgPolygon.hpp"

namespace Elpida
{
	template <typename T>
	class SvgSuperSampler
	{
	public:
		[[nodiscard]]
		SvgColor<T> CalculatePixelColor(
			const std::vector<SvgEdge<T>>& edges,
			T x,
			T y,
			const SvgCalculatedPaint<T>& paint,
			SvgFillRule fillRule) const
		{
			T r = 0.0;
			T g = 0.0;
			T b = 0.0;
			T a = 0.0;

			const T subSamples = _subSamplesOffsets.size();

			// we take multiple samples inside the tiny area of the pixel.
			// We assume the pixel itself has a canvas, and we start at (0,0)
			// of the pixel and take samples and advance by a step at a time
			// (eg next sample will be (subSampleStep, 0), next (2 * subSampleStep, 0) etc).
			// in the end we average the total channels we have got.

			for (auto& sampleOffset : _subSamplesOffsets)
			{
				CalculateSample(edges, x, y, paint, fillRule, sampleOffset, r, g, b, a);
			}

			r /= subSamples;
			g /= subSamples;
			b /= subSamples;
			a /= subSamples;

			return {r, g, b, a * paint.Opacity()};
		}

		[[nodiscard]]
		std::size_t GetSampleCount() const
		{
			return _subSamplesOffsets.size();
		}

		SvgSuperSampler()
			: SvgSuperSampler(1)
		{
		}

		explicit SvgSuperSampler(std::size_t subSamples)
		{
			if (subSamples == 0)
			{
				subSamples = 1;
			}

			auto generator = std::mt19937(12345); // NOLINT(*-msc51-cpp)
			auto distribution = std::uniform_real_distribution<T>(-0.5, 0.5);
			_subSamplesOffsets.emplace_back(0, 0);
			for (std::size_t i = 0; i < subSamples - 1; ++i)
			{
				// Drawn one at a time: the evaluation order of function arguments differs between compilers
				const auto offsetX = distribution(generator);
				const auto offsetY = distribution(generator);
				_subSamplesOffsets.emplace_back(offsetX, offsetY);
			}

			// we NEED predetermined randomness to produce the same result at every time
		}

	private:
		std::vector<SvgPoint<T>> _subSamplesOffsets;

		static void CalculateSample(
			const std::vector<SvgEdge<T>>& edges,
			T x, T y,
			const SvgCalculatedPaint<T>& paint,
			SvgFillRule fillRule, const SvgPoint<T>& sampleOffset, T& r, T& g,
			T& b, T& a)
		{
			SvgPoint point = SvgPoint(x + T(0.5), y + T(0.5)) + sampleOffset;

			// TODO: Optimize with lambda. Measure impact of the removal of branch
			bool inside = fillRule == SvgFillRule::NonZero
							  ? SvgPolygon<T>::IsPointInsideNonZero(point, edges)
							  : SvgPolygon<T>::IsPointInsideEvenOdd(point, edges);

			auto color = paint.CalculateColor(point);
			r += color.R();
			g += color.G();
			b += color.B();

			if (inside)
			{
				a += color.A();
			}
		}
	};
} // Elpida

#endif //ELPIDA_SVGSUPERSAMPLER_HPP
