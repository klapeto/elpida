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
// Created by klapeto on 11/12/2023.
//

#ifndef ELPIDA_SVG_SVGVIEWBOX_HPP
#define ELPIDA_SVG_SVGVIEWBOX_HPP

#include <string_view>

#include "Elpida/Svg/SvgNumber.hpp"
#include "Elpida/Svg/SvgPoint.hpp"
#include "Elpida/Xml/ParseException.hpp"

namespace Elpida
{
	template <typename T>
	class SvgViewBox
	{
	public:
		[[nodiscard]]
		bool IsValid() const
		{
			return _width > 0.0 && _height > 0.0;
		}

		[[nodiscard]]
		const SvgPoint<T>& GetMin() const
		{
			return _min;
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
		T GetWidth() const
		{
			return _width;
		}

		[[nodiscard]]
		T GetHeight() const
		{
			return _height;
		}

		[[nodiscard]]
		T GetLength() const
		{
			return _length;
		}

		SvgViewBox()
			: _width(0.0),
			  _height(0.0),
			  _length(0.0)
		{
		}

		SvgViewBox(T minX, T minY, T width, T height)
			: _min(minX, minY),
			  _width(width),
			  _height(height),
			  _length(0.0)
		{
			if (_width > 0.0 && _height > 0.0)
			{
				CalculateLength();
			}
		}

		explicit SvgViewBox(const std::string_view view)
		{
			if (view.empty())
			{
				_width = 0;
				_height = 0;
				return;
			}

			CharacterStream stream(view);

			auto callback = [](auto c) { return CharacterStream::IsSpace(c) || c == ',' || c == '%'; };

			try
			{
				const auto minX = SvgNumber<T>::ParseNumber(stream);
				stream.Skip(callback);

				if (stream.Eof())
				{
					_width = 0;
					_height = 0;
					return;
					//throw ParseException("Unexpected Eof: expected view box 'minX minY width height'");
				}

				const auto minY = SvgNumber<T>::ParseNumber(stream);

				_min = SvgPoint<T>(minX, minY);

				stream.Skip(callback);

				if (stream.Eof())
				{
					_min = {};
					_width = 0;
					_height = 0;
					return;
					//throw ParseException("Unexpected Eof: expected view box 'minX minY width height'");
				}

				_width = SvgNumber<T>::ParseNumber(stream);
				stream.Skip(callback);

				if (stream.Eof())
				{
					_min = {};
					_width = 0;
					_height = 0;
					return;
					//throw ParseException("Unexpected Eof: expected view box 'minX minY width height'");
				}

				_height = SvgNumber<T>::ParseNumber(stream);
			}
			catch (const ParseException&)
			{
				_min = {};
				_width = 0;
				_height = 0;
			}

			CalculateLength();
		}

	private:
		SvgPoint<T> _min;
		T _width;
		T _height;
		T _length;

		void CalculateLength()
		{
			_length = std::sqrt(_width * _width + _height * _height) / std::sqrt(T(2.0));
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGVIEWBOX_HPP
