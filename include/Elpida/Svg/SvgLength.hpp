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

#ifndef ELPIDA_SVG_SVGCOORDINATE_HPP
#define ELPIDA_SVG_SVGCOORDINATE_HPP

#include <string_view>

#include "Elpida/Svg/SvgNumber.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Svg/SvgUnits.hpp"
#include "Elpida/Xml/CharacterStream.hpp"

namespace Elpida
{
	template <typename T>
	class SvgLength final
	{
	public:
		[[nodiscard]]
		constexpr T GetValue() const
		{
			return _value;
		}

		[[nodiscard]]
		constexpr SvgUnits GetUnits() const
		{
			return _units;
		}

		[[nodiscard]]
		T CalculateValue(const SvgBaseCalculationContext<T>& calculationContext, T orig, T length) const
		{
			switch (_units)
			{
			case SvgUnits::Raw:
			case SvgUnits::Px:
				return _value;
			case SvgUnits::Pt:
				return _value / T(72.0) * calculationContext.GetDpi();
			case SvgUnits::Pc:
				return _value / T(6.0) * calculationContext.GetDpi();
			case SvgUnits::Mm:
				return _value / T(25.4) * calculationContext.GetDpi();
			case SvgUnits::Cm:
				return _value / T(2.54) * calculationContext.GetDpi();
			case SvgUnits::In:
				return _value * calculationContext.GetDpi();
			case SvgUnits::Percent:
				return orig + (_value / T(100.0) * length);
			case SvgUnits::Em:
				return _value * calculationContext.GetNumber("font-size");
			case SvgUnits::Ex:
				return _value * calculationContext.GetNumber("font-size") * T(0.52);
			default:
				return _value;
			}
		}

		[[nodiscard]]
		T CalculateValue(const SvgBaseCalculationContext<T>& calculationContext, T length) const
		{
			return CalculateValue(calculationContext, 0, length);
		}

		constexpr SvgLength()
			: _value(0), _units(SvgUnits::Raw)
		{
		}

		constexpr explicit SvgLength(const T value, const SvgUnits units)
			: _value(value), _units(units)
		{
		}

		explicit SvgLength(std::string_view view)
			: _units(SvgUnits::Raw)
		{
			if (view.empty()) return;
			try
			{
				CharacterStream stream(view);
				_value = SvgNumber<T>::ParseNumber(stream);
				_units = ParseUnits(stream);
			}
			catch (const ParseException&)
			{
				_value = 0;
				_units = SvgUnits::Raw;
			}
		}

		~SvgLength() = default;

	private:
		T _value;
		SvgUnits _units;

		static SvgUnits ParseUnits(CharacterStream& stream)
		{
			stream.SkipSpace();
			if (stream.Eof()) return SvgUnits::Px;

			auto callback = [&stream](char c, SvgUnits units)
			{
				if (!stream.Next())
				{
					throw ParseException("Unexpected EOF. Expected letter after");
				}
				if (stream.Current() != c)
				{
					throw ParseException("Unexpected character: expected '" + std::string() + c);
				}
				stream.Next();
				return units;
			};
			switch (stream.Current())
			{
			case 'p':
				if (!stream.Next())
				{
					throw ParseException("Unexpected EOF. Expected letter after 'p'");
				}
				switch (stream.Current())
				{
				case 'x':
					stream.Next();
					return SvgUnits::Px;
				case 't':
					stream.Next();
					return SvgUnits::Pt;
				case 'c':
					stream.Next();
					return SvgUnits::Pc;
				default:
					throw ParseException("Unexpected character: expected 'px', 'pt', 'pc'");
				}
			case 'm':
				return callback('m', SvgUnits::Mm);
			case 'c':
				return callback('m', SvgUnits::Cm);
			case 'i':
				return callback('n', SvgUnits::In);
			case '%':
				stream.Next();
				return SvgUnits::Percent;
			case 'e':
				if (!stream.Next())
				{
					throw ParseException("Unexpected EOF. Expected letter after 'e'");
				}
				switch (stream.Current())
				{
				case 'm':
					stream.Next();
					return SvgUnits::Em;
				case 'x':
					stream.Next();
					return SvgUnits::Ex;
				default:
					throw ParseException("Unexpected character: expected 'em', 'ex'");
				}
			default:
				throw ParseException("Unexpected character: expected unit");
			}
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGCOORDINATE_HPP
