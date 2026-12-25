////////////////////////////////////////////////////////////////////////////////
//  Copyright (c) 2026 Ioannis Panagiotopoulos
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <https://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////////////

//
// Created by klapeto on 23/11/26.
//

#ifndef ELPIDA_SVGSHAPEFRAGMENT_HPP
#define ELPIDA_SVGSHAPEFRAGMENT_HPP

#include <utility>
#include <vector>

#include "Elpida/Svg/SvgCalculatedPaint.hpp"
#include "Elpida/Svg/SvgFillRule.hpp"
#include "Elpida/Svg/SvgEdge.hpp"
#include "Elpida/Svg/SvgCompositingMode.hpp"
#include "Elpida/Svg/SvgBlendMode.hpp"

namespace Elpida
{
	template <typename T>
	class SvgShapeFragment
	{
	public:
		[[nodiscard]]
		const std::vector<SvgEdge<T>>& Edges() const
		{
			return _edges;
		}

		[[nodiscard]]
		const SvgCalculatedPaint<T>& Paint() const
		{
			return _paint;
		}

		[[nodiscard]]
		SvgFillRule FillRule() const
		{
			return _fillRule;
		}

		[[nodiscard]]
		T GetOpacity() const
		{
			return _opacity;
		}

		[[nodiscard]]
		SvgCompositingMode CompositingMode() const
		{
			return _compositingMode;
		}

		[[nodiscard]]
		SvgBlendMode BlendMode() const
		{
			return _blendMode;
		}

		[[nodiscard]]
		const SvgBounds<T>& GetBounds() const
		{
			return _bounds;
		}

		SvgShapeFragment(
			std::vector<SvgEdge<T>>&& edges,
			SvgCalculatedPaint<T> paint,
			const SvgFillRule fillRule,
			const SvgBlendMode blendMode,
			const SvgCompositingMode compositingMode,
			const SvgBounds<T>& bounds,
			T opacity)
			: _edges(std::move(edges)), _paint(std::move(paint)), _bounds(bounds),
			  _fillRule(fillRule),
			  _blendMode(blendMode), _compositingMode(compositingMode), _opacity(opacity)
		{
		}

		SvgShapeFragment(SvgShapeFragment&& other) noexcept = default;
		SvgShapeFragment& operator=(SvgShapeFragment&& other) noexcept = default;
		SvgShapeFragment(const SvgShapeFragment& other) = delete;
		SvgShapeFragment& operator=(const SvgShapeFragment& other) = delete;
		~SvgShapeFragment() = default;

	private:
		std::vector<SvgEdge<T>> _edges;
		SvgCalculatedPaint<T> _paint;
		SvgBounds<T> _bounds;
		SvgFillRule _fillRule;
		SvgBlendMode _blendMode;
		SvgCompositingMode _compositingMode;
		T _opacity;
	};
} // Elpida

#endif //ELPIDA_SVGSHAPEFRAGMENT_HPP
