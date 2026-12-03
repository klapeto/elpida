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
// Created by klapeto on 8/3/2024.
//

#ifndef ELPIDA_SVGCALCULATIONCONTEXT_HPP
#define ELPIDA_SVGCALCULATIONCONTEXT_HPP

#include "Elpida/Svg/SvgViewBox.hpp"
#include "Elpida/Svg/SvgFill.hpp"
#include "Elpida/Svg/SvgStroke.hpp"
#include "Elpida/Svg/SvgCalculatedViewPort.hpp"
#include "Elpida/Svg/SvgElement.hpp"
#include "Elpida/Svg/SvgViewPort.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"

#include <stack>
#include <vector>
#include <unordered_map>
#include <string>
#include <string_view>

namespace Elpida
{
	class XmlMap;

	template <typename T>
	class SvgCalculationContext: public SvgBaseCalculationContext<T>
	{
	public:
		[[nodiscard]]
		const SvgFill<T>& GetFill() const
		{
			return _fills.back().value;
		}

		[[nodiscard]]
		const SvgStroke<T>& GetStroke() const
		{
			return _stokes.back().value;
		}

		[[nodiscard]]
		const SvgViewBox<T>& GetViewBox() const override
		{
			return _viewBox.top().value;
		}

		[[nodiscard]]
		const SvgCalculatedViewPort<T>& GetViewPort() const
		{
			return _viewPort.top().value;
		}

		[[nodiscard]]
		std::string_view GetValue(const std::string_view& name) const override
		{
			auto itr = _stackedValues.find(name);
			if (itr != _stackedValues.end())
			{
				auto& stack = (*itr).second;
				if (stack.empty()) return "";
				return stack.top().value;
			}
			return "";
		}

		[[nodiscard]]
		T GetNumber(const std::string_view& name) const override
		{
			T value = 0.0;
			SvgNumber<T>::TryParseNumber(GetValue(name), value);
			return value;
		}

		[[nodiscard]]
		SvgTransform<T> CalculateTransform() const
		{
			SvgTransform<T> transform;

			for (auto& thisTransform : _transforms)
			{
				transform.Multiply(thisTransform.value);
			}

			return transform;
		}

		[[nodiscard]]
		T GetOpacity() const
		{
			return _opacities.back().value;
		}

		void Push(const SvgElement<T>& element)
		{
			_currentDepth++;

			for (auto& pair : element.GetProperties())
			{
				auto& stack = _stackedValues[pair.first];
				stack.push({pair.second, _currentDepth});
			}

			if (!element.GetTransform().IsIdentity())
			{
				_transforms.push_back({element.GetTransform(), _currentDepth});
			}

			if (element.GetFill().IsSet())
			{
				_fills.push_back({element.GetFill(), _currentDepth});
			}

			if (element.GetStroke().IsSet())
			{
				_stokes.push_back({element.GetStroke(), _currentDepth});
			}

			if (element.GetOpacity() != 1.0)
			{
				_opacities.push_back({_opacities.back().value * element.GetOpacity(), _currentDepth});
			}

			if (element.GetName() == "svg")
			{
				SvgViewPort<T> viewPort(element.GetProperties());

				_viewPort.push({
						SvgCalculatedViewPort<T>(
							viewPort.GetX().CalculateValue(*this, GetViewPort().GetWidth()),
							viewPort.GetY().CalculateValue(*this, GetViewPort().GetHeight()),
							viewPort.GetWidth().CalculateValue(*this, GetViewPort().GetWidth()),
							viewPort.GetHeight().CalculateValue(*this, GetViewPort().GetHeight())),
						_currentDepth
					}
				);

				auto viewBox = SvgViewBox<T>(element.GetProperties().GetValue("viewBox"));
				if (viewBox.IsValid())
				{
					_viewBox.push({viewBox, _currentDepth});
				}
				else
				{
					auto& latestViewPort = _viewPort.top().value;
					_viewBox.push({
						SvgViewBox(latestViewPort.GetX(), latestViewPort.GetY(), latestViewPort.GetWidth(),
								   latestViewPort.GetHeight()),
						_currentDepth
					});
				}
			}
		}

		void Pop()
		{
			_currentDepth--;
			for (auto& pair : _stackedValues)
			{
				auto& stack = pair.second;

				while (!stack.empty() && stack.top().index > _currentDepth)
				{
					stack.pop();
				}
			}
			while (!_viewBox.empty() && _viewBox.top().index > _currentDepth)
			{
				_viewBox.pop();
			}

			while (!_transforms.empty() && _transforms.back().index > _currentDepth)
			{
				_transforms.pop_back();
			}

			while (!_viewPort.empty() && _viewPort.top().index > _currentDepth)
			{
				_viewPort.pop();
			}

			while (!_fills.empty() && _fills.back().index > _currentDepth)
			{
				_fills.pop_back();
			}

			while (!_stokes.empty() && _stokes.back().index > _currentDepth)
			{
				_stokes.pop_back();
			}

			while (!_opacities.empty() && _opacities.back().index > _currentDepth)
			{
				_opacities.pop_back();
			}
		}

		SvgCalculationContext(T rootFontSize, T dpi)
			: SvgBaseCalculationContext<T>(rootFontSize, dpi), _currentDepth(1)
		{
			auto& stack = _stackedValues["font-size"];
			stack.push({std::to_string(rootFontSize), _currentDepth});
			_viewBox.push({SvgViewBox<T>(0, 0, 0, 0), _currentDepth});
			_viewPort.push({SvgCalculatedViewPort<T>(0, 0, 300, 150), _currentDepth});
			_fills.push_back({{}, _currentDepth});
			_stokes.push_back({{}, _currentDepth});
			_opacities.push_back({1.0, _currentDepth});
		}

	private:
		template <typename TS>
		class StackedValue
		{
		public:
			TS value;
			std::size_t index;
		};

		std::stack<StackedValue<SvgViewBox<T>>> _viewBox;
		std::stack<StackedValue<SvgCalculatedViewPort<T>>> _viewPort;
		std::vector<StackedValue<SvgTransform<T>>> _transforms;
		std::vector<StackedValue<SvgFill<T>>> _fills;
		std::vector<StackedValue<SvgStroke<T>>> _stokes;
		std::vector<StackedValue<T>> _opacities;
		std::unordered_map<std::string_view, std::stack<StackedValue<std::string>>> _stackedValues;
		std::size_t _currentDepth;
	};
} // Elpida

#endif //ELPIDA_SVGCALCULATIONCONTEXT_HPP
