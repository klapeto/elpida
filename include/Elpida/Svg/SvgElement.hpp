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
// Created by klapeto on 20/12/2023.
//

#ifndef ELPIDA_SVG_SVGELEMENT_HPP
#define ELPIDA_SVG_SVGELEMENT_HPP

#include "Elpida/Svg/SvgUse.hpp"
#include "Elpida/Svg/SvgFill.hpp"
#include "Elpida/Svg/SvgPath.hpp"
#include "Elpida/Svg/SvgRectangle.hpp"
#include "Elpida/Svg/SvgStroke.hpp"
#include "Elpida/Svg/SvgTransform.hpp"
#include "Elpida/Xml/XmlElement.hpp"
#include "Elpida/Svg/SvgCircle.hpp"
#include "Elpida/Svg/SvgEllipse.hpp"
#include "Elpida/Svg/SvgLine.hpp"
#include "Elpida/Svg/SvgVisibility.hpp"
#include "Elpida/Svg/SvgUtilities.hpp"
#include "Elpida/Svg/SvgGradient.hpp"
#include "Elpida/Svg/SvgElementType.hpp"

namespace Elpida
{
	template <typename T>
	class SvgElement
	{
	public:

		using ImplType = std::variant<std::monostate, SvgPath<T>, SvgRectangle<T>, SvgCircle<T>, SvgEllipse<T>, SvgLine
							   <T>, SvgUse<T>, SvgGradient<T>>;

		[[nodiscard]]
		const std::string& GetId() const
		{
			return _id;
		}

		[[nodiscard]]
		const std::string& GetName() const
		{
			return _name;
		}

		[[nodiscard]]
		const SvgTransform<T>& GetTransform() const
		{
			return _transform;
		}

		[[nodiscard]]
		const XmlMap& GetProperties() const
		{
			return _properties;
		}

		[[nodiscard]]
		const std::vector<SvgElement<T>>& GetChildren() const
		{
			return _children;
		}

		[[nodiscard]]
		const SvgFill<T>& GetFill() const
		{
			return _fill;
		}

		[[nodiscard]]
		const SvgStroke<T>& GetStroke() const
		{
			return _stroke;
		}

		[[nodiscard]]
		T GetOpacity() const
		{
			return _opacity;
		}

		[[nodiscard]]
		bool IsVisible() const
		{
			return _visible;
		}

		[[nodiscard]]
		const ImplType& GetImplementation() const
		{
			return _implementation;
		}

		[[nodiscard]]
		SvgElementType GetType() const
		{
			return _type;
		}

		SvgElement()
			: _type(SvgElementType::NonRenderable),  _opacity(1.0), _visible(false)
		{
		}

		explicit SvgElement(const XmlElement& element, SvgElement<T>& document)
			:_type(SvgElementType::NonRenderable), _opacity(1.0), _visible(true)
		{
			_properties = SvgUtilities::GetElementProperties(element);
			SvgUtilities::ConditionallyAssignProperty(_properties, "id", _id);
			SvgUtilities::ConditionallyAssignProperty(_properties, "transform", _transform);

			SvgUtilities::ConditionallyAssignProperty(_properties, "opacity",
										  _opacity,
										  [](const auto& s)
										  {
											  T v;
											  return SvgNumber<T>::TryParseNumber(s, v) ? v : 1.0;
										  });
			SvgUtilities::ConditionallyAssignProperty(_properties, "display",
										  _visible,
										  [](const auto& s)
										  {
											  return static_cast<bool>(SvgVisibility(s));
										  });

			_fill = SvgFill<T>(GetProperties());
			_stroke = SvgStroke<T>(GetProperties());

			_name = element.GetName();

			if (_name == "path")
			{
				_type = SvgElementType::Path;
				_implementation = SvgPath<T>(element.GetAttributes());
			}
			else if (_name == "g")
			{
				_type = SvgElementType::Group;
			}
			else if (_name == "svg")
			{
				_type = SvgElementType::Svg;
			}
			else if (_name == "rect")
			{
				_type = SvgElementType::Rectangle;
				_implementation = SvgRectangle<T>(element.GetAttributes());
			}
			else if (_name == "circle")
			{
				_type = SvgElementType::Circle;
				_implementation = SvgCircle<T>(element.GetAttributes());
			}
			else if (_name == "ellipse")
			{
				_type = SvgElementType::Ellipse;
				_implementation = SvgEllipse<T>(element.GetAttributes());
			}
			else if (_name == "line")
			{
				_type = SvgElementType::Line;
				_implementation = SvgLine<T>(element.GetAttributes());
			}
			else if (_name == "use")
			{
				_type = SvgElementType::Use;
				_implementation = SvgUse<T>(element.GetAttributes());
			}
			else if (_name == "linearGradient" || _name == "radialGradient")
			{
				_type = SvgElementType::Gradient;
				_implementation = SvgGradient<T>(element);
			}

			for (auto& child : element.GetChildren())
			{
				_children.emplace_back(child, document);
			}
		}

		SvgElement(const SvgElement&) = default;
		SvgElement(SvgElement&& other) noexcept = default;
		SvgElement& operator=(SvgElement&&) noexcept = default;
		SvgElement& operator=(const SvgElement&) = default;
		virtual ~SvgElement() = default;

	private:
		std::string _id;
		std::string _name;
		SvgTransform<T> _transform;
		XmlMap _properties;
		std::vector<SvgElement<T>> _children;
		SvgFill<T> _fill;
		SvgStroke<T> _stroke;
		ImplType _implementation;
		SvgElementType _type;
		T _opacity;
		bool _visible;
	};
} // Elpida

#endif //ELPIDA_SVG_SVGELEMENT_HPP
