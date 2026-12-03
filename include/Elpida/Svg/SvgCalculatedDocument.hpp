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
// Created by klapeto on 1/4/2024.
//

#ifndef ELPIDA_SVGCALCULATEDDOCUMENT_HPP
#define ELPIDA_SVGCALCULATEDDOCUMENT_HPP

#include <unordered_map>

#include "Elpida/Svg/SvgSvgElement.hpp"
#include "Elpida/Svg/SvgPreserveAspectRatio.hpp"
#include "Elpida/Svg/SvgCalculatedShape.hpp"
#include "Elpida/Svg/SvgCalculationContext.hpp"
#include "Elpida/Svg/SvgTransform.hpp"
#include "Elpida/Svg/SvgViewBox.hpp"
#include "Elpida/Svg/SvgCalculatedViewPort.hpp"
#include "Elpida/Svg/SvgUse.hpp"

namespace Elpida
{
	template <typename T>
	class SvgCalculatedDocument
	{
	public:
		[[nodiscard]]
		const SvgCalculatedShape<T>& GetRootShape() const
		{
			return _rootShape;
		}

		[[nodiscard]]
		SvgCalculatedShape<T>& GetRootShape()
		{
			return _rootShape;
		}

		[[nodiscard]]
		const SvgCalculatedViewPort<T>& GetViewPort() const
		{
			return _viewPort;
		}

		SvgCalculatedDocument() = default;

		explicit SvgCalculatedDocument(const SvgElement<T>& document, T scale = 1.0)
		{
			auto& rootSvgElement = reinterpret_cast<const SvgSvgElement<T>&>(document);
			auto& viewBox = rootSvgElement.GetViewBox();
			auto& viewPort = rootSvgElement.GetViewPort();

			SvgCalculationContext<T> calculationContext(1.0, 96.0);

			_viewPort = SvgCalculatedViewPort<T>(
				0,
				0,
				viewPort.GetWidth().CalculateValue(calculationContext, 300.0),
				viewPort.GetHeight().CalculateValue(calculationContext, 150.0));

			auto calculatedViewBox = viewBox.IsValid()
										 ? viewBox
										 : SvgViewBox<T>(0, 0, _viewPort.GetWidth(), _viewPort.GetHeight());


			std::unordered_map<std::string, const SvgElement<T>*> elementsMap;

			AppendToMap(elementsMap, document);

			_rootShape = CalculateShape(document, rootSvgElement, elementsMap, calculationContext);

			auto transform = CalculateTransform(_viewPort, calculatedViewBox,
												rootSvgElement.GetPreserveAspectRatio());

			transform.Scale(scale, scale);

			_rootShape.Transform(transform);
			_viewPort = SvgCalculatedViewPort<T>(0, 0, _viewPort.GetWidth() * scale, _viewPort.GetHeight() * scale);
		}

	private:
		SvgCalculatedShape<T> _rootShape;
		SvgCalculatedViewPort<T> _viewPort;

		static void AppendToMap(std::unordered_map<std::string, const SvgElement<T>*>& map, const SvgElement<T>& element)
		{
			auto id = element.GetId();
			if (!id.empty())
			{
				map[id] = &element;
			}
			for (auto& child : element.GetChildren())
			{
				AppendToMap(map, child);
			}
		}

		static SvgTransform<T> CalculateTransform(const SvgCalculatedViewPort<T>& viewPort,
												  const SvgViewBox<T>& viewBox,
												  const SvgPreserveAspectRatio& preserveAspectRatio)
		{
			if (!viewBox.IsValid()) return {};
			auto vbX = viewBox.GetMinX();
			auto vbY = viewBox.GetMinY();
			auto vbWidth = viewBox.GetWidth();
			auto vbHeight = viewBox.GetHeight();

			auto eX = viewPort.GetX();
			auto eY = viewPort.GetY();
			auto eWidth = viewPort.GetWidth();
			auto eHeight = viewPort.GetHeight();

			auto alignX = preserveAspectRatio.GetAlignX();
			auto alignY = preserveAspectRatio.GetAlignY();
			auto meetOrSlice = preserveAspectRatio.GetType();

			auto scaleX = eWidth / vbWidth;
			auto scaleY = eHeight / vbHeight;

			if (alignX != SvgAxisAlignType::None && meetOrSlice == SvgAlignType::Meet)
			{
				if (scaleX > scaleY)
				{
					scaleX = scaleY;
				}
				else
				{
					scaleY = scaleX;
				}
			}
			else if (alignX != SvgAxisAlignType::None && meetOrSlice == SvgAlignType::Slice)
			{
				if (scaleX < scaleY)
				{
					scaleX = scaleY;
				}
				else
				{
					scaleY = scaleX;
				}
			}

			auto translateX = eX - (vbX * scaleX);
			auto translateY = eY - (vbY * scaleY);

			if (alignX == SvgAxisAlignType::Mid)
			{
				translateX += (eWidth - vbWidth * scaleX) / T(2.0);
			}
			else if (alignX == SvgAxisAlignType::Max)
			{
				translateX += (eWidth - vbWidth * scaleX);
			}

			if (alignY == SvgAxisAlignType::Mid)
			{
				translateY += (eHeight - vbHeight * scaleY) / T(2.0);
			}
			else if (alignY == SvgAxisAlignType::Max)
			{
				translateY += (eHeight - vbHeight * scaleY);
			}

			SvgTransform<T> transform;
			transform.Translate(translateX, translateY)
					 .Scale(scaleX, scaleY);

			return transform;
		}

		static std::vector<SvgPathInstance<T>> GetPaths(const SvgElement<T>& element,
														const std::unordered_map<std::string, const SvgElement<T>*>& shapesMap,
														const SvgCalculationContext<T>& calculationContext, bool clipPath)
		{
			switch (element.GetType())
			{
			case SvgElementType::NonRenderable:
				break;
			case SvgElementType::Path:
				return std::get<SvgPath<T>>(element.GetImplementation()).CalculatePaths();
			case SvgElementType::Rectangle:
				return std::get<SvgRectangle<T>>(element.GetImplementation()).CalculatePaths(calculationContext);
			case SvgElementType::Circle:
				return std::get<SvgCircle<T>>(element.GetImplementation()).CalculatePaths(calculationContext);
			case SvgElementType::Ellipse:
				return std::get<SvgEllipse<T>>(element.GetImplementation()).CalculatePaths(calculationContext);
			case SvgElementType::Line:
				return std::get<SvgLine<T>>(element.GetImplementation()).CalculatePaths(calculationContext);
			case SvgElementType::Group:
				if (!clipPath) return {};
			case SvgElementType::ClipPath:
				{
					if (element.GetChildren().empty()) return {};
					std::vector<SvgPathInstance<T>> returnValues;
					returnValues.reserve(element.GetChildren().size());
					for (auto& child : element.GetChildren())
					{
						auto childPaths = GetPaths(child, shapesMap, calculationContext, clipPath);
						for (auto& childPath: childPaths)
						{
							returnValues.push_back(childPath);
						}
					}
					return returnValues;
				}

			case SvgElementType::Use:
				{
					auto& href = std::get<SvgUse<T>>(element.GetImplementation()).GetHref();
					if (!href.empty())
					{
						auto key = href.substr(1);
						auto itr = shapesMap.find(key);
						if (itr != shapesMap.end())
						{
							return GetPaths(*itr->second, shapesMap, calculationContext, clipPath);
						}
					}
				}
				break;
			default:
				return {};
			}
			return {};
		}

		[[nodiscard]]
		static SvgCalculatedShape<T> CalculateShape(
			const SvgElement<T>& document,
			const SvgElement<T>& element,
			const std::unordered_map<std::string, const SvgElement<T>*>& elementsMap,
			SvgCalculationContext<T>& calculationContext)
		{
			calculationContext.Push(element);
			std::vector<SvgPathInstance<T>> paths = GetPaths(element, elementsMap, calculationContext, false);

			auto stackedOpacity = calculationContext.GetOpacity();

			auto calculatedInstance = SvgCalculatedShape<T>(std::move(paths), calculationContext.GetFill(),
															calculationContext.GetStroke(), elementsMap, stackedOpacity,
															calculationContext);

			auto transform = calculationContext.CalculateTransform();
			if (!transform.IsIdentity())
			{
				calculatedInstance.Transform(transform);
			}

			std::vector<SvgCalculatedShape<T>> children;
			children.reserve(element.GetChildren().size());
			for (auto& child : element.GetChildren())
			{
				if (child.GetType() != SvgElementType::NonRenderable && child.IsVisible())
				{
					children.push_back(CalculateShape(document, child, elementsMap, calculationContext));
				}
			}
			calculatedInstance.AddChildren(std::move(children));

			calculationContext.Pop();
			return calculatedInstance;
		}
	};
} // Elpida

#endif //ELPIDA_SVGCALCULATEDDOCUMENT_HPP
