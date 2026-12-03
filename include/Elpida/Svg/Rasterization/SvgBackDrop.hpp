////////////////////////////////////////////////////////////////////////////////
//  Copyright (c) 2025-2026 Ioannis Panagiotopoulos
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
// Created by klapeto on 6/3/2024.
//

#ifndef ELPIDA_SVG_SVGFRAMEBUFFER_HPP
#define ELPIDA_SVG_SVGFRAMEBUFFER_HPP

#include <cstddef>
#include <future>
#include <vector>

#include "Elpida/Svg/Rasterization/SvgSuperSampler.hpp"
#include "Elpida/Svg/SvgColor.hpp"

namespace Elpida
{
	template <typename T>
	class SvgBackDrop final
	{
	public:
		[[nodiscard]]
		std::size_t GetWidth() const
		{
			return _width;
		}

		[[nodiscard]]
		std::size_t GetHeight() const
		{
			return _height;
		}

		[[nodiscard]]
		std::vector<SvgColor<T>>& GetColorData()
		{
			return _colorData;
		}

		void Clear()
		{
			for (auto& i : _colorData)
			{
				i = {};
			}
		}

		SvgBackDrop()
			: _width(0), _height(0)
		{
		}

		SvgBackDrop(std::size_t width, std::size_t height)
			:_width(width), _height(height)
		{
			_colorData.resize(width * height);
		}

		SvgBackDrop(const SvgBackDrop&) = delete;
		SvgBackDrop& operator=(const SvgBackDrop&) = delete;

		SvgBackDrop(SvgBackDrop&& other) noexcept
			: _colorData(std::move(other._colorData)), _width(other._width), _height(other._height)
		{
		}

		SvgBackDrop& operator=(SvgBackDrop&& other) noexcept
		{
			_height = other._height;
			_width = other._width;
			_colorData = std::move(other._colorData);
			return *this;
		}

		~SvgBackDrop() = default;

	private:
		std::vector<SvgColor<T>> _colorData;
		std::size_t _width;
		std::size_t _height;
	};
} // Elpida

#endif //ELPIDA_SVG_SVGFRAMEBUFFER_HPP
