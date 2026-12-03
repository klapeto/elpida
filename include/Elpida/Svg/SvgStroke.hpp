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
// Created by klapeto on 21/12/2023.
//

#ifndef ELPIDA_SVG_SVGSTROKE_HPP
#define ELPIDA_SVG_SVGSTROKE_HPP

#include <vector>

#include "Elpida/Svg/SvgLineJoin.hpp"
#include "Elpida/Svg/SvgLineCap.hpp"
#include "Elpida/Svg/SvgPaint.hpp"
#include "Elpida/Svg/SvgLength.hpp"
#include "Elpida/Svg/SvgUnits.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{
	template <typename T>
	class SvgStroke : public SvgPaint<T>
	{
	public:
		[[nodiscard]]
		const std::vector<SvgLength<T>>& GetDashes() const
		{
			return _dashes;
		}

		[[nodiscard]]
		SvgLineJoin GetLineJoin() const
		{
			return _lineJoin;
		}

		[[nodiscard]]
		SvgLineCap GetLineCap() const
		{
			return _lineCap;
		}

		[[nodiscard]]
		const SvgLength<T>& GetDashOffset() const
		{
			return _dashOffset;
		}

		[[nodiscard]]
		const SvgLength<T>& GetWidth() const
		{
			return _width;
		}

		[[nodiscard]]
		T GetMiterLimit() const
		{
			return _miterLimit;
		}

		SvgStroke()
			: SvgPaint<T>(), _lineJoin(SvgLineJoin::Miter), _lineCap(SvgLineCap::Butt), _width(1.0, SvgUnits::Px),
			  _miterLimit(4.0)
		{
		}

		explicit SvgStroke(const XmlMap& properties)
			: SvgStroke()
		{
			SvgPaint<T>::ParseColor(properties.GetValue("stroke"));
			SvgPaint<T>::ParseOpacity(properties.GetValue("stroke-opacity"));
			ParseWidth(properties.GetValue("stroke-width"));
			ParseDashArray(properties.GetValue("stroke-dasharray"));
			ParseDashOffset(properties.GetValue("stroke-dashoffset"));
			ParseLineCap(properties.GetValue("stroke-linecap"));
			ParseLineJoin(properties.GetValue("stroke-linejoin"));
			ParseMiterLimit(properties.GetValue("stroke-miterlimit"));
		}

	private:
		std::vector<SvgLength<T>> _dashes;
		SvgLineJoin _lineJoin;
		SvgLineCap _lineCap;
		SvgLength<T> _dashOffset;
		SvgLength<T> _width;
		T _miterLimit;

		void ParseDashArray(const std::string& value)
		{
			if (value.empty()) return;

			CharacterStream stream(value);

			stream.SkipSpace();

			if (stream.ConsumeNextCharsCond("none"))
			{
				return;
			}

			while (!stream.Eof())
			{
				_dashes.push_back(SvgLength<T>(stream.GetStringViewWhile([](auto c)
				{
					return !CharacterStream::IsSpace(c) && c != ',';
				})));
				stream.Next();
			}
		}

		void ParseWidth(const std::string& value)
		{
			if (value.empty()) return;

			_width = SvgLength<T>(value);
		}

		void ParseLineCap(const std::string& value)
		{
			if (value.empty()) return;

			CharacterStream stream(value);
			stream.SkipSpace();
			switch (stream.Current())
			{
			case 'b':
				stream.Next();
				if (stream.ConsumeNextChars("utt"))
				{
					_lineCap = SvgLineCap::Butt;
				}
				break;
			case 'r':
				stream.Next();
				if (stream.ConsumeNextChars("ound"))
				{
					_lineCap = SvgLineCap::Round;
				}
				break;
			case 's':
				stream.Next();
				if (stream.ConsumeNextChars("quare"))
				{
					_lineCap = SvgLineCap::Square;
				}
				break;
			default:
				_lineCap = SvgLineCap::Butt;
				break;
			}
		}

		void ParseLineJoin(const std::string& value)
		{
			if (value.empty()) return;

			CharacterStream stream(value);

			stream.SkipSpace();

			switch (stream.Current())
			{
			case 'm':
				stream.Next();
				if (stream.ConsumeNextChars("iter"))
				{
					_lineJoin = SvgLineJoin::Miter;
				}
				break;
			case 'r':
				stream.Next();
				if (stream.ConsumeNextChars("ound"))
				{
					_lineJoin = SvgLineJoin::Round;
				}
				break;
			case 'b':
				stream.Next();
				if (stream.ConsumeNextChars("evel"))
				{
					_lineJoin = SvgLineJoin::Bevel;
				}
				break;
			default:
				_lineJoin = SvgLineJoin::Miter;
			}
		}

		void ParseMiterLimit(const std::string& value)
		{
			if (value.empty()) return;
			SvgNumber<T>::TryParseNumber(value, _miterLimit);
		}

		void ParseDashOffset(const std::string& dashOffset)
		{
			if (dashOffset.empty()) return;
			_dashOffset = SvgLength<T>(dashOffset);
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGSTROKE_HPP
