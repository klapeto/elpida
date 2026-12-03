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
// Created by klapeto on 22/12/2023.
//

#ifndef ELPIDA_SVG_SVGSVGELEMENT_HPP
#define ELPIDA_SVG_SVGSVGELEMENT_HPP

#include "Elpida/Svg/SvgElement.hpp"
#include "Elpida/Svg/SvgPreserveAspectRatio.hpp"
#include "Elpida/Svg/SvgViewBox.hpp"
#include "Elpida/Svg/SvgViewPort.hpp"

namespace Elpida
{
	template <typename T>
	class SvgSvgElement : public SvgElement<T>
	{
	public:
		[[nodiscard]]
		const SvgViewBox<T>& GetViewBox() const
		{
			return _viewBox;
		}

		[[nodiscard]]
		const SvgViewPort<T>& GetViewPort() const
		{
			return _viewPort;
		}

		[[nodiscard]]
		const SvgPreserveAspectRatio& GetPreserveAspectRatio() const
		{
			return _preserveAspectRatio;
		}

		SvgSvgElement() = default;

		SvgSvgElement(const XmlElement& element)
			: SvgSvgElement<T>(element, *this)
		{

		}

		SvgSvgElement(const XmlElement& element, SvgElement<T>& document)
			: SvgElement<T>(element, document)
		{
			_viewPort = SvgViewPort<T>(element.GetAttributes());
			try
			{
				SvgUtilities::ConditionallyAssignProperty(SvgElement<T>::GetProperties(), "viewBox", _viewBox);
			}
			catch (const ParseException&)
			{
				_viewBox = SvgViewBox<T>(0, 0, 0, 0);
			}

			SvgUtilities::ConditionallyAssignProperty(SvgElement<T>::GetProperties(),"preserveAspectRatio", _preserveAspectRatio);
		}

	private:
		SvgViewBox<T> _viewBox;
		SvgViewPort<T> _viewPort;
		SvgPreserveAspectRatio _preserveAspectRatio;
	};
} // Elpida

#endif //ELPIDA_SVG_SVGSVGELEMENT_HPP
