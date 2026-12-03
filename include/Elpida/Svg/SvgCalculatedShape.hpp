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

#ifndef ELPIDA_SVGCALCULATEDSHAPE_HPP
#define ELPIDA_SVGCALCULATEDSHAPE_HPP

#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgCalculatedPaint.hpp"
#include "Elpida/Svg/SvgCalculatedStroke.hpp"
#include "Elpida/Svg/SvgCalculatedFill.hpp"
#include "Elpida/Svg/SvgPolygon.hpp"
#include "Elpida/Svg/SvgBaseCalculationContext.hpp"
#include "Elpida/Svg/SvgBlendMode.hpp"
#include "Elpida/Svg/SvgCompositingMode.hpp"

#include <vector>
#include <optional>

namespace Elpida
{
	template <typename T>
	class SvgCalculatedShape
	{
	public:
		[[nodiscard]]
		const SvgPolygon<T>& GetFillPolygon() const
		{
			return _fillPolygon;
		}

		[[nodiscard]]
		const SvgPolygon<T>& GetStrokePolygon() const
		{
			return _strokePolygon;
		}

		[[nodiscard]]
		const std::vector<SvgPathInstance<T>>& GetPaths() const
		{
			return _paths;
		}

		[[nodiscard]]
		const std::vector<SvgCalculatedShape>& GetChildren() const
		{
			return _children;
		}

		[[nodiscard]]
		std::vector<SvgCalculatedShape>& GetChildren()
		{
			return _children;
		}

		[[nodiscard]]
		const SvgBounds<T>& GetBounds() const
		{
			return _bounds;
		}

		[[nodiscard]]
		const std::optional<SvgCalculatedFill<T>>& GetFill() const
		{
			return _fill;
		}

		[[nodiscard]]
		const std::optional<SvgCalculatedStroke<T>>& GetStroke() const
		{
			return _stroke;
		}

		[[nodiscard]]
		std::optional<SvgCalculatedFill<T>>& GetFill()
		{
			return _fill;
		}

		[[nodiscard]]
		std::optional<SvgCalculatedStroke<T>>& GetStroke()
		{
			return _stroke;
		}

		[[nodiscard]]
		T GetOpacity() const
		{
			return _opacity;
		}

		[[nodiscard]]
		SvgCompositingMode CompositingMode() const
		{
			return _compositingMode;
		}

		[[nodiscard]]
		SvgBlendMode BlendMode() const
		{
			return _blendMode;
		}

		void Transform(const SvgTransform<T>& transform)
		{
			for (auto& path : _paths)
			{
				path.Transform(transform);
			}

			for (auto& path : _clipPaths)
			{
				path.Transform(transform);
			}

			if (_fill.has_value())
			{
				_fill->Transform(transform);
			}

			if (_stroke.has_value())
			{
				_stroke->Transform(transform);
			}

			for (auto& child : _children)
			{
				child.Transform(transform);
			}
			Recalculate();
		}

		void AddChildren(std::vector<SvgCalculatedShape<T>>&& children)
		{
			_children = std::move(children);
			Recalculate();
		}

		SvgCalculatedShape()
			: _opacity(1.0), _blendMode(SvgBlendMode::Normal), _compositingMode(SvgCompositingMode::SourceOver)
		{
		}

		explicit SvgCalculatedShape(
			std::vector<SvgPathInstance<T>>&& paths,
			const SvgFill<T>& fill,
			const SvgStroke<T>& stroke,
			const std::unordered_map<std::string, const SvgElement<T>*>& elementsMap,
			T opacity,
			const SvgBaseCalculationContext<T>& calculationContext)
			: _paths(std::move(paths)), _opacity(opacity), _blendMode(SvgBlendMode::Normal),
			  _compositingMode(SvgCompositingMode::SourceOver)
		{
			Recalculate();

			if (fill.IsSet())
			{
				_fill = SvgCalculatedFill(fill, _bounds, elementsMap, calculationContext);
			}

			if (stroke.IsSet())
			{
				_stroke = SvgCalculatedStroke(stroke, _bounds, elementsMap, calculationContext);
			}

			_blendMode = SvgBlendModeParser::Parse(calculationContext.GetValue("mix-blend-mode"));
		}

	private:
		std::vector<SvgPathInstance<T>> _paths;
		std::vector<SvgPathInstance<T>> _clipPaths;
		std::vector<SvgCalculatedShape> _children;
		std::optional<SvgCalculatedFill<T>> _fill;
		std::optional<SvgCalculatedStroke<T>> _stroke;
		SvgBounds<T> _bounds;
		SvgPolygon<T> _fillPolygon;
		SvgPolygon<T> _strokePolygon;
		T _opacity;
		SvgBlendMode _blendMode;
		SvgCompositingMode _compositingMode;

		void Recalculate()
		{
			_bounds = SvgBounds<T>::CreateMinimum();

			for (auto& child : _children)
			{
				_bounds.Merge(child.GetBounds());
			}

			if (_fill.has_value())
			{
				_fillPolygon = Polygonize(_paths);
				_bounds.Merge(_fillPolygon.GetBounds());
			}

			if (_stroke.has_value())
			{
				_strokePolygon = PolygonizeStroke(*this);
				_bounds.Merge(_strokePolygon.GetBounds());
			}
		}

		enum PointFlags
		{
			NONE = 0,
			CORNER = 0x01,
			BEVEL = 0x02,
			LEFT = 0x04
		};

		static constexpr SvgFloat tessTol = 0.25;

		class SvgRasterizerPoint : public SvgPoint<T>
		{
		public:
			const SvgPoint<T>& GetDirection() const
			{
				return _direction;
			}

			const SvgPoint<T>& GetExtrusion() const
			{
				return _extrusion;
			}

			SvgPoint<T>& GetExtrusion()
			{
				return _extrusion;
			}

			void SetDirection(const SvgPoint<T>& direction)
			{
				_direction = direction;
			}

			void SetExtrusion(const SvgPoint<T>& extrusion)
			{
				_extrusion = extrusion;
			}

			[[nodiscard]]
			PointFlags GetFlags() const
			{
				return _flags;
			}

			void AppendFlag(const PointFlags flag)
			{
				_flags = static_cast<PointFlags>(_flags | flag);
			}

			bool HasFlag(const PointFlags flag) const
			{
				return _flags & flag;
			}

			void SetFlag(const PointFlags flag)
			{
				_flags = flag;
			}

			SvgRasterizerPoint()
				: SvgPoint<T>(), _flags(NONE)
			{
			}

			SvgRasterizerPoint(const T x, const T y)
				: SvgPoint<T>(x, y), _flags(NONE)
			{
			}

			SvgRasterizerPoint(const SvgPoint<T>& point, const PointFlags flags)
				: SvgPoint<T>(point), _flags(flags)
			{
			}

			explicit SvgRasterizerPoint(const SvgPoint<T>& point)
				: SvgPoint<T>(point), _flags(NONE)
			{
			}

			SvgRasterizerPoint(const T x,
							   const T y,
							   const T dx,
							   const T dy,
							   const T dmx,
							   const T dmy,
							   const PointFlags flags)
				: SvgPoint<T>(x, y),
				  _direction(dx, dy),
				  _extrusion(dmx, dmy),
				  _flags(flags)
			{
			}

			SvgRasterizerPoint(const SvgRasterizerPoint&) = default;
			SvgRasterizerPoint& operator=(const SvgRasterizerPoint&) = default;
			SvgRasterizerPoint(SvgRasterizerPoint&&) noexcept = default;
			SvgRasterizerPoint& operator=(SvgRasterizerPoint&&) noexcept = default;

		private:
			SvgPoint<T> _direction;
			SvgPoint<T> _extrusion;
			PointFlags _flags;
		};

		static int CurveDivs(const T r, const T arc)
		{
			const T da = std::acos(r / (r + tessTol)) * T(2.0);
			int divs = static_cast<int>(std::ceil(arc / da));
			if (divs < 2) divs = 2;
			return divs;
		}

		static void AddPoint(std::vector<SvgRasterizerPoint>& points, const SvgPoint<T>& point,
							 const PointFlags flags)
		{
			if (!points.empty())
			{
				auto& lastPoint = points.back();
				if (lastPoint == point)
				{
					lastPoint.AppendFlag(flags);
					return;
				}
			}

			points.emplace_back(point, flags);
		}

		static void AddEdge(std::vector<SvgEdge<T>>& edges, const SvgPoint<T>& a, const SvgPoint<T>& b)
		{
			// Skip horizontal edges
			if (a.GetY() == b.GetY())
			{
				return;
			}

			if (a.GetY() < b.GetY())
			{
				edges.emplace_back(a, b, 1);
			}
			else
			{
				edges.emplace_back(b, a, -1);
			}
		}

		static void InitClosed(SvgPoint<T>& left,
							   SvgPoint<T>& right,
							   const SvgPoint<T>& p0,
							   const SvgPoint<T>& p1,
							   const T lineWidth)
		{
			const T w = lineWidth * T(0.5);

			auto delta = p1 - p0;
			const auto length = delta.Normalize();

			const auto p = p0 + (delta * (length * T(0.5)));

			const auto inverseDelta = delta.GetInverse();

			left = p - (inverseDelta * w);
			right = p + (inverseDelta * w);
		}

		static void ButtCap(std::vector<SvgEdge<T>>& edges,
							SvgPoint<T>& left,
							SvgPoint<T>& right,
							const SvgPoint<T>& p,
							const SvgPoint<T>& delta,
							const T lineWidth,
							const bool connect)
		{
			const T w = lineWidth * T(0.5);

			const auto inverseDelta = delta.GetInverse();

			const SvgPoint thisLeft = p - (inverseDelta * w);
			const SvgPoint thisRight = p + (inverseDelta * w);

			AddEdge(edges, thisLeft, thisRight);

			if (connect)
			{
				AddEdge(edges, left, thisLeft);
				AddEdge(edges, thisRight, right);
			}
			left = thisLeft;
			right = thisRight;
		}

		static void SquareCap(std::vector<SvgEdge<T>>& edges,
							  SvgPoint<T>& left,
							  SvgPoint<T>& right,
							  const SvgPoint<T>& p,
							  const SvgPoint<T>& delta,
							  const T lineWidth,
							  const bool connect)
		{
			const T w = lineWidth * T(0.5);

			const auto newPoint = p - delta * w;

			const auto inverseDelta = delta.GetInverse();

			const SvgPoint thisLeft = newPoint - (inverseDelta * w);
			const SvgPoint thisRight = newPoint + (inverseDelta * w);

			AddEdge(edges, thisLeft, thisRight);

			if (connect)
			{
				AddEdge(edges, left, thisLeft);
				AddEdge(edges, thisRight, right);
			}
			left = thisLeft;
			right = thisRight;
		}

		static void RoundCap(std::vector<SvgEdge<T>>& edges,
							 SvgPoint<T>& left,
							 SvgPoint<T>& right,
							 const SvgPoint<T>& p,
							 const SvgPoint<T>& delta,
							 const T lineWidth,
							 const std::size_t ncap,
							 const bool connect)
		{
			const T w = lineWidth * T(0.5);

			const auto inverseDelta = delta.GetInverse();

			SvgPoint<T> thisLeft;
			SvgPoint<T> thisRight;
			SvgPoint<T> previousPoint;

			for (std::size_t i = 0; i < ncap; i++)
			{
				const T a = static_cast<T>(i) / static_cast<T>(ncap - 1) * SvgUtilities::Pi;
				const T ax = std::cos(a) * w;
				const T ay = std::sin(a) * w;

				auto currentPoint = p - (inverseDelta * ax) - (delta * ay);

				if (i > 0)
				{
					AddEdge(edges, previousPoint, currentPoint);
				}

				previousPoint = currentPoint;

				if (i == 0)
				{
					thisLeft = currentPoint;
				}
				else if (i == ncap - 1)
				{
					thisRight = currentPoint;
				}
			}

			if (connect)
			{
				AddEdge(edges, left, thisLeft);
				AddEdge(edges, thisRight, right);
			}

			left = thisLeft;
			right = thisRight;
		}

		static void BevelJoin(std::vector<SvgEdge<T>>& edges,
							  SvgPoint<T>& left,
							  SvgPoint<T>& right,
							  const SvgRasterizerPoint& p0,
							  const SvgRasterizerPoint& p1,
							  const T lineWidth)
		{
			const T w = lineWidth * T(0.5);
			const auto dl0 = p0.GetDirection().GetInverse();
			const auto dl1 = p1.GetDirection().GetInverse();

			const auto leftA = p1 - (dl0 * w);
			const auto rightA = p1 + (dl0 * w);

			const auto leftB = p1 - (dl1 * w);
			const auto rightB = p1 + (dl1 * w);

			AddEdge(edges, leftA, left);
			AddEdge(edges, leftB, leftA);

			AddEdge(edges, right, rightA);
			AddEdge(edges, rightA, rightB);

			left = leftB;
			right = rightB;
		}

		static void MiterJoin(std::vector<SvgEdge<T>>& edges,
							  SvgPoint<T>& left,
							  SvgPoint<T>& right,
							  const SvgRasterizerPoint& p0,
							  const SvgRasterizerPoint& p1,
							  const T lineWidth)
		{
			const T w = lineWidth * T(0.5);

			const auto dl0 = p0.GetDirection().GetInverse();
			const auto dl1 = p1.GetDirection().GetInverse();

			SvgPoint<T> left1;
			SvgPoint<T> right1;

			if (p1.HasFlag(PointFlags::LEFT))
			{
				left1 = p1 - (p1.GetExtrusion() * w);

				AddEdge(edges, left1, left);

				const auto right0 = p1 + (dl0 * w);
				right1 = p1 + (dl1 * w);

				AddEdge(edges, right, right0);
				AddEdge(edges, right0, right1);
			}
			else
			{
				const auto left0 = p1 - (dl0 * w);
				left1 = p1 - (dl1 * w);

				AddEdge(edges, left0, left);
				AddEdge(edges, left1, left0);

				right1 = p1 + (p1.GetExtrusion() * w);
				AddEdge(edges, right, right1);
			}

			left = left1;
			right = right1;
		}

		static void RoundJoin(std::vector<SvgEdge<T>>& edges,
							  SvgPoint<T>& left,
							  SvgPoint<T>& right,
							  const SvgRasterizerPoint& p0,
							  const SvgRasterizerPoint& p1,
							  const T lineWidth,
							  const std::size_t ncap)
		{
			const T w = lineWidth * T(0.5);
			const auto dl0 = p0.GetDirection().GetInverse();
			const auto dl1 = p1.GetDirection().GetInverse();
			const T a0 = std::atan2(dl0.GetY(), dl0.GetX());
			const T a1 = std::atan2(dl1.GetY(), dl1.GetX());
			T da = a1 - a0;

			if (da < SvgUtilities::Pi) da += SvgUtilities::Pi * 2;
			if (da > SvgUtilities::Pi) da -= SvgUtilities::Pi * 2;

			auto nV = static_cast<int>(std::ceil((std::abs(da) / SvgUtilities::Pi) * static_cast<T>(ncap)));
			if (nV < 2) nV = 2;

			std::size_t n = nV;
			if (n > ncap) n = ncap;

			SvgPoint left0 = left;
			SvgPoint right0 = right;

			for (std::size_t i = 0; i < n; i++)
			{
				const T u = static_cast<T>(i) / static_cast<T>(n - 1);
				const T a = a0 + u * da;
				SvgPoint angle(std::cos(a) * w, std::sin(a) * w);

				auto left1 = p1 - angle;
				auto right1 = p1 + angle;

				AddEdge(edges, left1, left0);
				AddEdge(edges, right0, right1);

				left0 = left1;
				right0 = right1;
			}

			left = left0;
			right = right0;
		}

		static void StraightJoin(std::vector<SvgEdge<T>>& edges,
								 SvgPoint<T>& left,
								 SvgPoint<T>& right,
								 const SvgRasterizerPoint& p1,
								 const T lineWidth)
		{
			const T w = lineWidth * T(0.5);
			const auto left0 = p1 - (p1.GetExtrusion() * w);
			const auto right0 = p1 + (p1.GetExtrusion() * w);

			AddEdge(edges, left0, left);
			AddEdge(edges, right, right0);

			left = left0;
			right = right0;
		}

		static void FlattenCubicBez(std::vector<SvgRasterizerPoint>& points,
									const SvgPoint<T>& start,
									const SvgPoint<T>& controlA,
									const SvgPoint<T>& controlB,
									const SvgPoint<T>& end,
									const int level,
									const PointFlags type)
		{
			if (level > 10)
			{
				return;
			}

			const T dx = end.GetX() - start.GetX();
			const T dy = end.GetY() - start.GetY();
			const T d2 = std::abs(((controlA.GetX() - end.GetX()) * dy) - ((controlA.GetY() - end.GetY()) * dx));
			const T d3 = std::abs(((controlB.GetX() - end.GetX()) * dy) - ((controlB.GetY() - end.GetY()) * dx));

			if ((d2 + d3) * (d2 + d3) < tessTol * (dx * dx + dy * dy))
			{
				AddPoint(points, end, type);
				return;
			}

			// We split the curve into 2
			const auto p1p2 = (start + controlA) * 0.5;
			const auto p2p3 = (controlA + controlB) * 0.5;
			const auto p3p4 = (controlB + end) * 0.5;
			const auto p1p2p3 = (p1p2 + p2p3) * 0.5;
			const auto p2p3p4 = (p2p3 + p3p4) * 0.5;
			const auto p1p2p3p4 = (p1p2p3 + p2p3p4) * 0.5; // Midpoint

			FlattenCubicBez(points, start, p1p2, p1p2p3, p1p2p3p4, level + 1, PointFlags::NONE);
			FlattenCubicBez(points, p1p2p3p4, p2p3p4, p3p4, end, level + 1, type);
		}

		static void ExpandStroke(std::vector<SvgEdge<T>>& edges,
								 std::vector<SvgRasterizerPoint>& points,
								 bool closed,
								 const SvgLineJoin lineJoin,
								 const SvgLineCap lineCap,
								 T lineWidth)
		{
			const auto ncap = CurveDivs(lineWidth * T(0.5), SvgUtilities::Pi);
			SvgRasterizerPoint left, right, firstLeft, firstRight;

			typename std::vector<SvgRasterizerPoint>::iterator p0;
			typename std::vector<SvgRasterizerPoint>::iterator p1;

			std::size_t s, e;

			// Build stroke edges
			if (closed)
			{
				p0 = --points.end();
				p1 = points.begin();
				s = 0;
				e = points.size();
			}
			else
			{
				p0 = points.begin();
				p1 = ++points.begin();
				s = 1;
				e = points.size() - 1;
			}

			if (closed)
			{
				InitClosed(left, right, *p0, *p1, lineWidth);
				firstLeft = left;
				firstRight = right;
			}
			else
			{
				// Add cap
				auto delta = *p1 - *p0;
				delta.Normalize();
				switch (lineCap)
				{
				case SvgLineCap::Butt:
					ButtCap(edges, left, right, *p0, delta, lineWidth, false);
					break;
				case SvgLineCap::Round:
					RoundCap(edges, left, right, *p0, delta, lineWidth, ncap, false);
					break;
				case SvgLineCap::Square:
					SquareCap(edges, left, right, *p0, delta, lineWidth, false);
					break;
				}
			}

			for (std::size_t i = s; i < e; ++i)
			{
				if (p1->HasFlag(PointFlags::CORNER))
				{
					if (lineJoin == SvgLineJoin::Round)
					{
						RoundJoin(edges, left, right, *p0, *p1, lineWidth, ncap);
					}
					else if (lineJoin == SvgLineJoin::Bevel || (p1->HasFlag(PointFlags::BEVEL)))
					{
						BevelJoin(edges, left, right, *p0, *p1, lineWidth);
					}
					else
					{
						MiterJoin(edges, left, right, *p0, *p1, lineWidth);
					}
				}
				else
				{
					StraightJoin(edges, left, right, *p1, lineWidth);
				}
				p0 = p1++;
			}

			if (closed)
			{
				// Loop it
				AddEdge(edges, firstLeft, left);
				AddEdge(edges, right, firstRight);
			}
			else
			{
				// Add cap
				auto delta = *p1 - *p0;
				delta.Normalize();

				if (lineCap == SvgLineCap::Butt)
				{
					ButtCap(edges, right, left, *p1, -delta, lineWidth, true);
				}
				else if (lineCap == SvgLineCap::Square)
				{
					SquareCap(edges, right, left, *p1, -delta, lineWidth, true);
				}
				else if (lineCap == SvgLineCap::Round)
				{
					RoundCap(edges, right, left, *p1, -delta, lineWidth, ncap, true);
				}
			}
		}

		static void PrepareStroke(std::vector<SvgRasterizerPoint>& points,
								  const T miterLimit,
								  const SvgLineJoin lineJoin)
		{
			// TODO: index based
			auto p0 = --points.end();
			auto p1 = points.begin();

			for (std::size_t i = 0; i < points.size(); ++i)
			{
				// Calculate segment direction and length
				SvgPoint direction = *p1 - *p0;
				direction.Normalize();
				p0->SetDirection(direction);

				// Advance
				p0 = p1++;
			}

			// calculate joins
			p0 = --points.end();
			p1 = points.begin();

			for (std::size_t i = 0; i < points.size(); ++i)
			{
				auto dl0 = p0->GetDirection().GetInverse();
				auto dl1 = p1->GetDirection().GetInverse();

				// Calculate extrusions
				p1->SetExtrusion((dl0 + dl1) * 0.5);

				const T dmr2 = p1->GetExtrusion().Product();
				if (dmr2 > 0.000001)
				{
					T s2 = T(1.0) / dmr2;
					if (s2 > 600.0)
					{
						s2 = 600.0;
					}
					p1->GetExtrusion() *= s2;
				}

				// Clear flags, but keep the corner.
				if (p1->HasFlag(PointFlags::CORNER))
				{
					p1->SetFlag(PointFlags::CORNER);
				}
				else
				{
					p1->SetFlag(NONE);
				}

				// Keep track of left turns.
				const auto cross =
					p1->GetDirection().GetX() * p0->GetDirection().GetY() -
					p0->GetDirection().GetX() * p1->GetDirection().
													GetY();
				if (cross > 0.0)
				{
					p1->AppendFlag(LEFT);
				}

				// Check to see if the corner needs to be beveled.
				if (p1->HasFlag(CORNER))
				{
					if ((dmr2 * miterLimit * miterLimit) < 1.0
						|| lineJoin == SvgLineJoin::Bevel
						|| lineJoin == SvgLineJoin::Round)
					{
						p1->AppendFlag(BEVEL);
					}
				}

				p0 = p1++;
			}
		}

		static SvgPolygon<T> Polygonize(const std::vector<SvgPathInstance<T>>& paths)
		{
			std::vector<SvgEdge<T>> edges;

			for (auto& pathInstance : paths)
			{
				std::vector<SvgRasterizerPoint> points;

				auto& curves = pathInstance.GetCurves();
				auto startPoint = pathInstance.GetStartPoint();
				// Flatten path
				AddPoint(points, startPoint, PointFlags::NONE);

				for (auto& curve : curves)
				{
					auto endPoint = curve.GetEnd();
					FlattenCubicBez(points,
									startPoint,
									curve.GetStartControl(),
									curve.GetEndControl(),
									endPoint,
									0,
									PointFlags::NONE);
					startPoint = endPoint;
				}

				// Close path
				AddPoint(points, startPoint, PointFlags::NONE);

				// Build edges
				for (std::size_t i = 0, j = points.size() - 1; i < points.size(); j = i++)
				{
					AddEdge(edges, points[j], points[i]);
				}
			}

			return SvgPolygon(std::move(edges));
		}

		static SvgPolygon<T> PolygonizeStroke(const SvgCalculatedShape<T>& shape)
		{
			if (!shape.GetStroke().has_value()) return {};

			std::vector<SvgEdge<T>> edges;

			constexpr T scale = 1.0;

			auto& stroke = shape.GetStroke().value();
			const T lineWidth = stroke.GetWidth() * scale;
			for (auto& path : shape.GetPaths())
			{
				auto& curves = path.GetCurves();
				if (curves.empty()) continue;

				std::vector<SvgRasterizerPoint> points;

				auto startPoint = path.GetStartPoint() * scale;
				AddPoint(points, startPoint, PointFlags::CORNER);

				for (const auto& curve : curves)
				{
					auto endPoint = curve.GetEnd() * scale;
					FlattenCubicBez(points,
									startPoint,
									curve.GetStartControl() * scale,
									curve.GetEndControl() * scale,
									endPoint,
									0,
									PointFlags::CORNER);

					startPoint = endPoint;
				}

				if (points.size() < 2)
				{
					continue;
				}

				bool closed = path.IsClosed();

				// If the first and last points are the same, remove the last, mark as closed path.
				if (points.front() == points.back())
				{
					points.pop_back();
					closed = true;
				}

				auto& dashesArray = stroke.GetDashes();
				if (!dashesArray.empty())
				{
					auto& calculatedDashes = stroke.GetDashes();
					bool dashState = true;
					if (closed)
					{
						points.push_back(points.front());
					}

					// Duplicate points -> points2.
					auto points2 = points;

					points.clear();

					auto current = points2.front();
					points.push_back(current);

					// Figure out dash offset.
					T allDashLength = 0.0;
					for (const auto dash : calculatedDashes)
					{
						allDashLength += dash;
					}

					if (calculatedDashes.size() & 1)
					{
						allDashLength *= 2.0;
					}

					// Find location inside pattern
					auto dashOffset = std::fmod(stroke.GetDashOffset(), allDashLength);
					if (dashOffset < 0.0)
					{
						dashOffset += allDashLength;
					}

					std::size_t dashIndex = 0;
					while (dashOffset > calculatedDashes[dashIndex])
					{
						dashOffset -= calculatedDashes[dashIndex];
						dashIndex = (dashIndex + 1) % calculatedDashes.size();
					}

					auto dashLength = (calculatedDashes[dashIndex] - dashOffset) * scale;
					T totalDistance = 0.0;
					for (std::size_t j = 1; j < points2.size();)
					{
						auto delta = points2[j] - current;
						const T distance = std::sqrt((delta.GetX() * delta.GetX()) + (delta.GetY() * delta.GetY()));

						if ((totalDistance + distance) > dashLength)
						{
							// Calculate intermediate point
							const T d = (dashLength - totalDistance) / distance;

							auto point = current + (delta * d);

							AddPoint(points, point, PointFlags::CORNER);

							// Stroke
							if (points.size() > 1 && dashState)
							{
								PrepareStroke(points, stroke.GetMiterLimit(), stroke.GetLineJoin());
								ExpandStroke(edges, points, false, stroke.GetLineJoin(), stroke.GetLineCap(),
											 lineWidth);
							}

							// Advance dash pattern
							dashState = !dashState;
							dashIndex = (dashIndex + 1) % calculatedDashes.size();
							dashLength = calculatedDashes[dashIndex] * scale;

							// Restart
							current = SvgRasterizerPoint(point, CORNER);
							totalDistance = 0.0;
							points.clear();
							points.push_back(current);
						}
						else
						{
							totalDistance += distance;
							current = points2[j];
							points.push_back(current);
							j++;
						}
					}

					// Stroke any leftover path
					if (points.size() > 1 && dashState)
					{
						ExpandStroke(edges, points, false, stroke.GetLineJoin(), stroke.GetLineCap(), lineWidth);
					}
				}
				else
				{
					PrepareStroke(points, stroke.GetMiterLimit(), stroke.GetLineJoin());
					ExpandStroke(edges, points, closed, stroke.GetLineJoin(), stroke.GetLineCap(), lineWidth);
				}
			}

			return SvgPolygon(std::move(edges));
		}

		template <typename>
		friend class SvgElement;
	};
} // Elpida

#endif //ELPIDA_SVGCALCULATEDSHAPE_HPP
