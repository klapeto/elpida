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
// Created by klapeto on 21/11/26.
//

#ifndef ELPIDA_SVGRENDERTILE_HPP
#define ELPIDA_SVGRENDERTILE_HPP

#include <cstddef>
#include <vector>

#include "Elpida/Svg/Rasterization/SvgShapeFragment.hpp"

namespace Elpida
{
	template <typename T>
	class SvgRenderFragment
	{
	public:
		[[nodiscard]]
		const std::vector<SvgShapeFragment<T>>& GetShapes() const
		{
			return _shapes;
		}

		[[nodiscard]]
		std::size_t StartX() const
		{
			return _startX;
		}

		[[nodiscard]]
		std::size_t StartY() const
		{
			return _startY;
		}

		[[nodiscard]]
		std::size_t EndX() const
		{
			return _endX;
		}

		[[nodiscard]]
		std::size_t EndY() const
		{
			return _endY;
		}

		void AddShape(SvgShapeFragment<T>&& shapeFragment)
		{
			_shapes.push_back(std::move(shapeFragment));
		}

		SvgRenderFragment(
			std::size_t startX,
			std::size_t endX,
			std::size_t startY,
			std::size_t endY)
			: _startX(startX),
			  _startY(startY),
			  _endX(endX),
			  _endY(endY)
		{
		}

		SvgRenderFragment(
			std::size_t startX,
			std::size_t endX,
			std::size_t startY,
			std::size_t endY, std::vector<SvgShapeFragment<T>>&& shapes)
			: _shapes(std::move(shapes)),
			  _startX(startX),
			  _startY(startY),
			  _endX(endX),
			  _endY(endY)
		{
		}

		SvgRenderFragment(SvgRenderFragment&& other) noexcept = default;
		SvgRenderFragment& operator=(SvgRenderFragment&& other) noexcept = default;
		SvgRenderFragment(const SvgRenderFragment& other) = delete;
		SvgRenderFragment& operator=(const SvgRenderFragment& other) = delete;
		~SvgRenderFragment() = default;

	private:
		std::vector<SvgShapeFragment<T>> _shapes;
		std::size_t _startX;
		std::size_t _startY;
		std::size_t _endX;
		std::size_t _endY;
	};
} // Elpida

#endif //ELPIDA_SVGRENDERTILE_HPP
