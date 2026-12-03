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

#ifndef ELPIDA_SVG_SVGFILL_HPP
#define ELPIDA_SVG_SVGFILL_HPP

#include "Elpida/Svg/SvgPaint.hpp"
#include "Elpida/Svg/SvgFillRule.hpp"
#include "Elpida/Svg/SvgUtilities.hpp"
#include "Elpida/Xml/XmlMap.hpp"

namespace Elpida
{
	template <typename T>
	class SvgFill : public SvgPaint<T>
	{
	public:
		[[nodiscard]]
		SvgFillRule GetFillRule() const
		{
			return _fillRule;
		}


		SvgFill()
			: SvgPaint<T>(), _fillRule(SvgFillRule::NonZero)
		{
		}

		explicit SvgFill(const XmlMap& properties)
			: SvgFill()
		{
			const auto finalProperties = SvgUtilities::GetElementProperties(properties);
			SvgPaint<T>::ParseColor(finalProperties.GetValue("fill"));
			SvgPaint<T>::ParseOpacity(finalProperties.GetValue("fill-opacity"));
			ParseFillRule(finalProperties.GetValue("fill-rule"));
		}
	private:
		SvgFillRule _fillRule;

		void ParseFillRule(const std::string& value)
		{
			if (value.empty()) return;
			CharacterStream stream(value);

			stream.SkipSpace();

			switch (stream.Current())
			{
			case 'e':
				stream.Next();
				if (stream.ConsumeNextChars("venodd"))
				{
					_fillRule = SvgFillRule::EvenOdd;
				}
				break;
			case 'n':
				stream.Next();
				if (stream.ConsumeNextChars("onzero"))
				{
					_fillRule = SvgFillRule::NonZero;
				}
				break;
			default:
				_fillRule = SvgFillRule::NonZero;
				break;
			}
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGFILL_HPP
