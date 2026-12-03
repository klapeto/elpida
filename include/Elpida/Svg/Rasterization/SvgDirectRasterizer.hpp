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
// Created by klapeto on 23/6/2024.
//

#ifndef ELPIDA_SVGDIRECTRASTERIZER_HPP
#define ELPIDA_SVGDIRECTRASTERIZER_HPP

#include <cstddef>
#include <vector>

#include "Elpida/Svg/Rasterization/SvgRenderFragment.hpp"
#include "Elpida/Svg/SvgBlender.hpp"
#include "Elpida/Svg/Rasterization/SvgBackDrop.hpp"
#include "Elpida/Svg/Rasterization/SvgSuperSampler.hpp"
#include "Elpida/Svg/SvgCalculatedDocument.hpp"
#include "Elpida/Svg/SvgCompositor.hpp"

namespace Elpida
{
	template <typename T>
	class SvgDirectRasterizer
	{
	public:
		static std::vector<SvgRenderFragment<T>> Fragment(const SvgCalculatedDocument<T>& document,
														  SvgBackDrop<T>& backDrop,
														  std::size_t tileWidth, std::size_t tileHeight)
		{
			std::vector<SvgRenderFragment<T>> fragments;
			auto width = backDrop.GetWidth();
			auto height = backDrop.GetHeight();

			for (std::size_t y = 0; y < height;)
			{
				auto endY = std::min(y + tileHeight - 1, height);
				for (std::size_t x = 0; x < width;)
				{
					auto endX = std::min(x + tileWidth - 1, width);
					fragments.emplace_back(x, endX, y, endY);
					x = endX + 1;
				}
				y = endY + 1;
			}

			CreateShape(document.GetRootShape(), fragments);
			return fragments;
		}

		static std::vector<SvgRenderFragment<T>> FragmentDistinct(const SvgCalculatedDocument<T>& document,
																  SvgBackDrop<T>& backDrop, std::size_t tileCount)
		{
			std::size_t tileWidth;
			std::size_t tileHeight;
			if (tileCount == 1)
			{
				tileWidth = backDrop.GetWidth();
				tileHeight = backDrop.GetHeight();
			}
			else
			{
				auto area = backDrop.GetWidth() * backDrop.GetHeight();
				auto rectSize = std::ceil(std::sqrt(area / tileCount));
				tileHeight = rectSize;
				tileWidth = rectSize;
			}

			return Fragment(document, backDrop, tileWidth, tileHeight);
		}

		void Rasterize(const SvgRenderFragment<T>& fragment, SvgBackDrop<T>& backDrop,
					   const SvgSuperSampler<T>& superSampler)
		{
			auto width = backDrop.GetWidth();
			auto height = backDrop.GetHeight();

			const std::size_t startY = std::max(static_cast<std::size_t>(0), fragment.StartY());
			const std::size_t startX = std::max(static_cast<std::size_t>(0), fragment.StartX());
			auto endY = std::min(height, fragment.EndY() + 1);
			auto endX = std::min(width, fragment.EndX() + 1);

			auto& colorData = backDrop.GetColorData();

			for (std::size_t y = startY; y < endY; ++y)
			{
				for (std::size_t x = startX; x < endX; ++x)
				{
					colorData[x + y * width] = {};
				}
			}

			for (auto& shapeFragment : fragment.GetShapes())
			{
				const SvgBlender<T> blender(shapeFragment.BlendMode());
				const SvgCompositor<T> compositor(shapeFragment.CompositingMode());

				for (std::size_t y = startY; y < endY; ++y)
				{
					for (std::size_t x = startX; x < endX; ++x)
					{
						RenderPixel(x, y, superSampler, blender, compositor, shapeFragment.Edges(), colorData,
									shapeFragment.Paint(), shapeFragment.FillRule(), width, shapeFragment.GetOpacity());
					}
				}
			}
		}

		void Reset()
		{
			_renderedPixels = 0;
		}

		[[nodiscard]]
		std::size_t GetRenderedPixels() const
		{
			return _renderedPixels;
		}

		SvgDirectRasterizer()
			: _renderedPixels(0)
		{
		}

	private:
		std::size_t _renderedPixels;

		void RenderPixel(
			std::size_t x, std::size_t y,
			const SvgSuperSampler<T>& superSampler,
			const SvgBlender<T>& blender,
			const SvgCompositor<T>& compositor,
			const std::vector<SvgEdge<T>>& edges,
			std::vector<SvgColor<T>>& backdropColors,
			const SvgCalculatedPaint<T>& paint,
			SvgFillRule fillRule,
			std::size_t width,
			T opacity
		)
		{
			auto calculatedColor = superSampler.CalculatePixelColor(edges, x, y, paint, fillRule)
											   .WithMultipliedAlpha(opacity);

			// See https://www.w3.org/TR/2015/CR-compositing-1-20150113/#generalformula
			auto& backdropColor = backdropColors[y * width + x];

			auto color = blender.Blend(calculatedColor, backdropColor);
			color = compositor.Composite(color, backdropColor);

			if (color.A() > 0.0)
			{
				// the color after these calculation is alpha pre-multiplied, so we need to un-premultiply
				backdropColor = SvgColor(color.R() / color.A(), color.G() / color.A(),
										 color.B() / color.A(),
										 color.A());
			}
			_renderedPixels++;
		}

		static void AssignEdges(const SvgCalculatedShape<T>& shape,
								const SvgBounds<T>& bounds,
								const std::vector<SvgEdge<T>>& edges,
								const SvgCalculatedPaint<T>& paint,
								const SvgFillRule fillRule,
								std::vector<SvgRenderFragment<T>>& fragments)
		{
			for (auto& fragment : fragments)
			{
				SvgBounds<T> fragmentBounds(fragment.StartX(), fragment.StartY(), fragment.EndX(), fragment.EndY());
				if (fragmentBounds.Intersects(bounds))
				{
					std::vector<SvgEdge<T>> shapeEdges;

					for (std::size_t i = 0; i < edges.size(); ++i)
					{
						auto& edge = edges[i];
						const SvgPoint<T>& a = edge.GetA();
						const SvgPoint<T>& b = edge.GetB();
						if ((std::floor(a.GetY() - 0.5) <= (fragment.EndY())) && (std::floor(b.GetY() + 0.5) >= (
							fragment.StartY())))
						{
							shapeEdges.push_back(edge);
						}
						else
						{
							if (std::floor(b.GetY() + 0.5) > fragment.EndY()) break;
						}
					}

					if (!shapeEdges.empty())
					{
						fragment.AddShape(SvgShapeFragment<T>(std::move(shapeEdges), paint,
															  fillRule, shape.BlendMode(), shape.CompositingMode(),
															  bounds,
															  shape.GetOpacity()));
					}
				}
			}
		}

		static void CreateShape(const SvgCalculatedShape<T>& shape,
								std::vector<SvgRenderFragment<T>>& segments)
		{
			auto& fill = shape.GetFill();
			if (fill.has_value() && !shape.GetFillPolygon().GetEdges().empty())
			{
				AssignEdges(shape, shape.GetFillPolygon().GetBounds(), shape.GetFillPolygon().GetEdges(),
							*shape.GetFill(),
							shape.GetFill()->GetFillRule(), segments);
			}

			auto& stroke = shape.GetStroke();
			if (stroke.has_value() && !shape.GetStrokePolygon().GetEdges().empty())
			{
				AssignEdges(shape, shape.GetStrokePolygon().GetBounds(), shape.GetStrokePolygon().GetEdges(),
							*shape.GetStroke(), SvgFillRule::NonZero, segments);
			}

			for (auto& child : shape.GetChildren())
			{
				CreateShape(child, segments);
			}
		}
	};
} // Elpida

#endif //ELPIDA_SVGDIRECTRASTERIZER_HPP
