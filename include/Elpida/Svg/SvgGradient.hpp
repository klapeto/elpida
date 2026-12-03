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

#ifndef ELPIDA_SVG_SVGGRADIENT_HPP
#define ELPIDA_SVG_SVGGRADIENT_HPP

#include "Elpida/Svg/SvgGradientStop.hpp"
#include "Elpida/Svg/SvgTransform.hpp"
#include "Elpida/Svg/SvgSpreadType.hpp"
#include "Elpida/Svg/SvgGradientUnits.hpp"
#include "Elpida/Svg/SvgGradientType.hpp"
#include "Elpida/Xml/XmlElement.hpp"

#include <string>
#include <vector>

namespace Elpida
{
	template <typename T>
	class SvgGradient
	{
	public:
		union GradientData
		{
			struct
			{
				SvgLength<T> x1;
				SvgLength<T> y1;
				SvgLength<T> x2;
				SvgLength<T> y2;
			} linear;

			struct
			{
				SvgLength<T> cx;
				SvgLength<T> cy;
				SvgLength<T> r;
				SvgLength<T> fx;
				SvgLength<T> fy;
			} radial;

			GradientData()
			{
			}
		};

		[[nodiscard]]
		const std::string& GetHref() const
		{
			return _href;
		}

		const std::vector<SvgGradientStop<T>>& GetStops() const
		{
			return _stops;
		}

		const SvgTransform<T>& GetGradientTransform() const
		{
			return _gradientTransform;
		}

		[[nodiscard]]
		SvgSpreadType GetSpreadType() const
		{
			return _spreadType;
		}

		[[nodiscard]]
		SvgGradientUnits GetUnits() const
		{
			return _units;
		}

		[[nodiscard]]
		SvgGradientType GetType() const
		{
			return _type;
		}

		[[nodiscard]]
		const GradientData& GetData() const
		{
			return _data;
		}

		explicit SvgGradient(const XmlElement& element)
			:  _type(SvgGradientType::Linear), _spreadType(SvgSpreadType::Pad)
		{
			auto properties = SvgUtilities::GetElementProperties(element);
			{
				auto& value = properties.GetValue("gradientUnits");
				if (!value.empty())
				{
					_units = value == "objectBoundingBox" ? SvgGradientUnits::Object : SvgGradientUnits::User;
				}
			}

			{
				auto& value = properties.GetValue("gradientTransform");
				if (!value.empty())
				{
					_gradientTransform = SvgTransform<T>(value);
				}
			}

			{
				auto& value = properties.GetValue("spreadMethod");
				if (!value.empty())
				{
					if (value == "pad")
					{
						_spreadType = SvgSpreadType::Pad;
					}
					else if (value == "reflect")
					{
						_spreadType = SvgSpreadType::Reflect;
					}
					else if (value == "repeat")
					{
						_spreadType = SvgSpreadType::Repeat;
					}
					// else
					// {
					// 	throw ParseException(value, "either 'pad' or 'reflect' or 'repeat'");
					// }
				}
			}

			_stops.reserve(element.GetChildren().size());
			for (auto& child : element.GetChildren())
			{
				if (child.GetName() == "stop")
				{
					_stops.emplace_back(child);
				}
			}
			_stops.shrink_to_fit();

			_href = element.GetAttributeValue("xlink:href");
			if (_href.empty())
			{
				_href = element.GetAttributeValue("href");
			}

			if (element.GetName() == "linearGradient")
			{
				ParseAsLinear(properties);
			}
			else
			{
				ParseAsRadial(properties);
			}
		}

	protected:
		std::string _href;
		std::vector<SvgGradientStop<T>> _stops;
		SvgTransform<T> _gradientTransform;
		SvgSpreadType _spreadType;
		SvgGradientUnits _units;
		SvgGradientType _type;
		GradientData _data;

		void ParseAsRadial(const XmlMap& properties)
		{
			_type = SvgGradientType::Radial;

			_data.radial.cx = SvgLength<T>(50.0, SvgUnits::Percent);
			_data.radial.cy = SvgLength<T>(50.0, SvgUnits::Percent);
			_data.radial.r = SvgLength<T>(50.0, SvgUnits::Percent);
			_data.radial.fx = SvgLength<T>(0.0, SvgUnits::Percent);
			_data.radial.fy = SvgLength<T>(0.0, SvgUnits::Percent);

			SvgUtilities::ConditionallyAssignProperty(properties,"cx", _data.radial.cx);
			SvgUtilities::ConditionallyAssignProperty(properties,"cy", _data.radial.cy);
			SvgUtilities::ConditionallyAssignProperty(properties,"r", _data.radial.r);

			if (_data.radial.r.GetValue() < 0.0)
			{
				_data.radial.r = SvgLength<T>(-_data.radial.r.GetValue(), _data.radial.r.GetUnits());
				//throw ParseException("negative radial gradient radius", "positive radius");
			}

			{
				auto& value = properties.GetValue("fx");
				if (!value.empty())
				{
					_data.radial.fx = SvgLength<T>(value);
				}
				else
				{
					_data.radial.fx = _data.radial.cx;
				}
			}

			{
				auto& value = properties.GetValue("fy");
				if (!value.empty())
				{
					_data.radial.fy = SvgLength<T>(value);
				}
				else
				{
					_data.radial.fy = _data.radial.cy;
				}
			}
		}

		void ParseAsLinear(const XmlMap& properties)
		{
			_data.linear.x1 = SvgLength<T>(0.0, SvgUnits::Percent);
			_data.linear.y1 = SvgLength<T>(0.0, SvgUnits::Percent);
			_data.linear.x2 = SvgLength<T>(100.0, SvgUnits::Percent);
			_data.linear.y2 = SvgLength<T>(100.0, SvgUnits::Percent);

			SvgUtilities::ConditionallyAssignProperty(properties, "x1", _data.linear.x1);
			SvgUtilities::ConditionallyAssignProperty(properties,"y1", _data.linear.y1);
			SvgUtilities::ConditionallyAssignProperty(properties,"x2", _data.linear.x2);
			SvgUtilities::ConditionallyAssignProperty(properties,"y2", _data.linear.y2);
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGGRADIENT_HPP
