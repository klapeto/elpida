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
// Created by klapeto on 23/1/2024.
//

#ifndef ELPIDA_SVG_SVGPATHPARSER_HPP
#define ELPIDA_SVG_SVGPATHPARSER_HPP

#include <vector>

#include "Elpida/Svg/SvgPathInstance.hpp"
#include "Elpida/Svg/SvgCubicBezierCurve.hpp"

namespace Elpida
{
	template <typename T>
	class SvgPathGenerator final
	{
	public:
		static constexpr T Kappa = 0.5522847493;
		// Length proportional to radius of a cubic bezier handle for 90deg arcs.

		std::vector<SvgPathInstance<T>>& GetPaths()
		{
			return _paths;
		}

		void Reset()
		{
			_paths.clear();
			_curves.clear();
		}

		void ParsePathData(const std::string& data)
		{
			if (data.empty()) return;
			CharacterStream stream(data);

			try
			{
				std::vector<T> currentArguments;
				currentArguments.reserve(8);

				while (!stream.Eof())
				{
					stream.SkipSpace();
					bool relative = false;
					switch (const auto c = stream.Current())
					{
					case 'm':
						relative = true;
						[[fallthrough]];
					case 'M':
						{
							CommitPath(_closed);
							_closed = false;
							ParseAllNumbers(stream, currentArguments);
							if (currentArguments.empty() || currentArguments.size() % 2 != 0)
							{
								throw ParseException("moveTo command requires x,y");
							}

							MoveTo(SvgPoint(currentArguments[0], currentArguments[1]), relative);

							for (std::size_t i = 2; i < currentArguments.size(); i += 2)
							{
								LineTo(SvgPoint(currentArguments[i], currentArguments[i + 1]), relative);
							}
						}

						break;
					case 'l':
						relative = true;
						[[fallthrough]];
					case 'L':
						{
							ParseAllNumbers(stream, currentArguments);
							if (currentArguments.empty() || currentArguments.size() % 2 != 0)
							{
								throw ParseException("lineTo command requires x,y");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i += 2)
							{
								LineTo(SvgPoint(currentArguments[i], currentArguments[i + 1]), relative);
							}
						}
						break;
					case 'h':
						relative = true;
						[[fallthrough]];
					case 'H':
						{
							ParseAllNumbers(stream, currentArguments);

							if (currentArguments.empty())
							{
								throw ParseException("horizontalLineTo command requires x");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i++)
							{
								HorizontalLineTo(currentArguments[i], relative);
							}
						}
						break;
					case 'v':
						relative = true;
						[[fallthrough]];
					case 'V':
						{
							ParseAllNumbers(stream, currentArguments);

							if (currentArguments.empty())
							{
								throw ParseException("verticallLineTo command requires x");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i++)
							{
								VerticalLineTo(currentArguments[i], relative);
							}
						}
						break;
					case 'c':
						relative = true;
						[[fallthrough]];
					case 'C':
						{
							ParseAllNumbers(stream, currentArguments);

							if (currentArguments.empty() || currentArguments.size() % 6 != 0)
							{
								throw ParseException("curveTo command requires x1 y1 x2 y2 x y");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i += 6)
							{
								CubicBezTo(
									SvgPoint(currentArguments[i], currentArguments[i + 1]),
									SvgPoint(currentArguments[i + 2], currentArguments[i + 3]),
									SvgPoint(currentArguments[i + 4], currentArguments[i + 5]),
									relative);
							}
						}
						break;
					case 's':
						relative = true;
						[[fallthrough]];
					case 'S':
						{
							ParseAllNumbers(stream, currentArguments);

							if (currentArguments.empty() || currentArguments.size() % 4 != 0)
							{
								throw ParseException("smoothCurveTo command requires x2 y2 x y");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i += 4)
							{
								CubicBezShortTo(
									SvgPoint(currentArguments[i], currentArguments[i + 1]),
									SvgPoint(currentArguments[i + 2], currentArguments[i + 3]),
									relative);
							}
						}
						break;
					case 'q':
						relative = true;
						[[fallthrough]];
					case 'Q':
						{
							ParseAllNumbers(stream, currentArguments);

							if (currentArguments.empty() || currentArguments.size() % 4 != 0)
							{
								throw ParseException("quadricCurveTo command requires x2 y2 x y");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i += 4)
							{
								QuadBezTo(
									SvgPoint(currentArguments[i], currentArguments[i + 1]),
									SvgPoint(currentArguments[i + 2], currentArguments[i + 3]),
									relative);
							}
						}
						break;
					case 't':
						relative = true;
						[[fallthrough]];
					case 'T':
						{
							ParseAllNumbers(stream, currentArguments);
							if (currentArguments.empty() || currentArguments.size() % 2 != 0)
							{
								throw ParseException("smoothQuadricCurveTo command requires x y");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i += 2)
							{
								QuadBezShortTo(
									SvgPoint(currentArguments[i], currentArguments[i + 1]),
									relative);
							}
						}
						break;
					case 'a':
						relative = true;
						[[fallthrough]];
					case 'A':
						{
							ParseAllNumbers(stream, currentArguments);

							if (currentArguments.empty() || currentArguments.size() % 7 != 0)
							{
								throw ParseException(
									"arc command requires rx ry x-axis-rotation large-arc-flag sweep-flag x y");
							}

							for (std::size_t i = 0; i < currentArguments.size(); i += 7)
							{
								ArcTo(
									currentArguments[i],
									currentArguments[i + 1],
									currentArguments[i + 2],
									std::abs(currentArguments[i + 3]) > 1e-6,
									std::abs(currentArguments[i + 4]) > 1e-6,
									SvgPoint(currentArguments[i + 5], currentArguments[i + 6]),
									relative);
							}
						}
						break;
					case 'Z':
						[[fallthrough]];
					case 'z':
						_closed = true;
						if (!_curves.empty())
						{
							_currentPoint = _moveToPoint;
							_previousControlPointB = _currentPoint;
							CommitPath(_closed);
						}
						_closed = false;
						_moveToPoint = _currentPoint;
						stream.Next();
						break;
					case 0:
						break;
					default:
						throw ParseException(c, "m,M,");
					}
				}
				CommitPath(_closed);
			}
			catch (const ParseException&)
			{
				_paths.clear();
			}
		}

		void MoveTo(const SvgPoint<T>& point, bool relative = false)
		{
			CommitPath(_closed);
			if (relative)
			{
				_moveToPoint += point;
			}
			else
			{
				_moveToPoint = point;
			}

			_currentPoint = _moveToPoint;
			_previousControlPointB = _currentPoint;
		}

		void LineTo(const SvgPoint<T>& point, bool relative = false)
		{
			const auto initialStartPoint = _currentPoint;

			if (relative)
			{
				_currentPoint += point;
			}
			else
			{
				_currentPoint = point;
			}

			LineTo(initialStartPoint, _currentPoint);
			_previousControlPointB = _currentPoint;
		}

		void HorizontalLineTo(T x, bool relative = false)
		{
			const auto initialStartPoint = _currentPoint;
			if (relative)
			{
				_currentPoint.GetRefX() += x;
			}
			else
			{
				_currentPoint.GetRefX() = x;
			}
			LineTo(initialStartPoint, _currentPoint);
			_previousControlPointB = _currentPoint;
		}

		void VerticalLineTo(T y, bool relative = false)
		{
			const auto initialStartPoint = _currentPoint;
			if (relative)
			{
				_currentPoint.GetRefY() += y;
			}
			else
			{
				_currentPoint.GetRefY() = y;
			}
			LineTo(initialStartPoint, _currentPoint);
			_previousControlPointB = _currentPoint;
		}

		void CubicBezTo(SvgPoint<T> controlPointA, SvgPoint<T> controlPointB, SvgPoint<T> endPoint,
						bool relative = false)
		{
			if (relative)
			{
				controlPointA += _currentPoint;
				controlPointB += _currentPoint;
				endPoint += _currentPoint;
			}

			_curves.emplace_back(controlPointA, controlPointB, endPoint);

			_previousControlPointB = controlPointB;
			_currentPoint = endPoint;
		}

		void CubicBezShortTo(SvgPoint<T> controlPointB, SvgPoint<T> endPoint, bool relative)
		{
			if (relative)
			{
				controlPointB += _currentPoint;
				endPoint += _currentPoint;
			}

			const SvgPoint<T> controlPointA(2 * _currentPoint.GetX() - controlPointB.GetX(),
											2 * _currentPoint.GetY() - controlPointB.GetY());

			_curves.emplace_back(controlPointA, controlPointB, endPoint);

			_previousControlPointB = controlPointB;
			_currentPoint = endPoint;
		}

		void QuadBezTo(SvgPoint<T> controlPoint, SvgPoint<T> endPoint, bool relative)
		{
			if (relative)
			{
				controlPoint += _currentPoint;
				endPoint += _currentPoint;
			}

			// Convert to cubic bezier
			const SvgPoint<T> controlPointA(
				_currentPoint.GetX() + T(2.0) / T(3.0) * (controlPoint.GetX() - _currentPoint.GetX()),
				_currentPoint.GetY() + T(2.0) / T(3.0) * (controlPoint.GetY() - _currentPoint.GetY()));

			const SvgPoint<T> controlPointB(
				endPoint.GetX() + T(2.0) / T(3.0) * (controlPoint.GetX() - endPoint.GetX()),
				endPoint.GetY() + T(2.0) / T(3.0) * (controlPoint.GetY() - endPoint.GetY()));

			_curves.emplace_back(controlPointA, controlPointB, endPoint);

			_previousControlPointB = controlPointB;
			_currentPoint = endPoint;
		}

		void QuadBezShortTo(SvgPoint<T> endPoint, bool relative)
		{
			if (relative)
			{
				endPoint += _currentPoint;
			}

			const T cx = 2 * _currentPoint.GetX() - _previousControlPointB.GetX();
			const T cy = 2 * _currentPoint.GetY() - _previousControlPointB.GetY();

			const SvgPoint<T> controlPointA(
				_currentPoint.GetX() + T(2.0) / T(3.0) * (cx - _currentPoint.GetX()),
				_currentPoint.GetY() + T(2.0) / T(3.0) * (cy - _currentPoint.GetY())
			);

			const SvgPoint<T> controlPointB(
				endPoint.GetX() + T(2.0) / T(3.0) * (cx - endPoint.GetX()),
				endPoint.GetY() + T(2.0) / T(3.0) * (cy - endPoint.GetY())
			);

			_curves.emplace_back(controlPointA, controlPointB, endPoint);

			_previousControlPointB = controlPointB;
			_currentPoint = endPoint;
		}

		void ArcTo(T radiusX, T radiusY, T xAxisRotation, bool largeArc, bool sweep, SvgPoint<T> endpoint,
				   bool relative)
		{
			auto rx = std::abs(radiusX); // y radius
			auto ry = std::abs(radiusY); // x radius
			const T rotx = xAxisRotation / T(180.0) * SvgUtilities::Pi; // x rotation angle
			const auto fa = largeArc; // Large arc
			const auto fs = sweep; // Sweep direction

			if (relative)
			{
				endpoint += _currentPoint;
			}

			T dx = _currentPoint.GetX() - endpoint.GetX();
			T dy = _currentPoint.GetY() - endpoint.GetY();
			T distance = std::sqrt(dx * dx + dy * dy);
			if (distance < 1e-6 || rx < 1e-6 || ry < 1e-6)
			{
				// The arc degenerates to a line
				LineTo(_currentPoint, endpoint);
				_currentPoint = endpoint;
				_previousControlPointB = endpoint;
				return;
			}

			const auto sinrx = std::sin(rotx);
			const auto cosrx = std::cos(rotx);

			// Convert to center point parameterization.
			// http://www.w3.org/TR/SVG11/implnote.html#ArcImplementationNotes
			// 1) Compute x1', y1'
			const T x1p = cosrx * dx / T(2.0) + sinrx * dy / T(2.0);
			const T y1p = -sinrx * dx / T(2.0) + cosrx * dy / T(2.0);
			distance = Square(x1p) / Square(rx) + Square(y1p) / Square(ry);
			if (distance > 1)
			{
				distance = std::sqrt(distance);
				rx *= distance;
				ry *= distance;
			}

			// 2) Compute cx', cy'
			T s = 0.0;
			T sa = Square(rx) * Square(ry) - Square(rx) * Square(y1p) - Square(ry) * Square(x1p);
			const T sb = Square(rx) * Square(y1p) + Square(ry) * Square(x1p);
			if (sa < 0.0)
			{
				sa = 0.0;
			}

			if (sb > 0.0)
			{
				s = std::sqrt(sa / sb);
			}

			if (fa == fs)
			{
				s = -s;
			}

			const T cxp = s * rx * y1p / ry;
			const T cyp = s * -ry * x1p / rx;

			// 3) Compute cx,cy from cx',cy'
			const T cx = (_currentPoint.GetX() + endpoint.GetX()) / T(2.0) + cosrx * cxp - sinrx * cyp;
			const T cy = (_currentPoint.GetY() + endpoint.GetY()) / T(2.0) + sinrx * cxp + cosrx * cyp;

			// 4) Calculate theta1, and delta theta.
			const T ux = (x1p - cxp) / rx;
			const T uy = (y1p - cyp) / ry;
			const T vx = (-x1p - cxp) / rx;
			const T vy = (-y1p - cyp) / ry;
			const T a1 = VectorAngle(1.0, 0.0, ux, uy); // Initial angle
			T da = VectorAngle(ux, uy, vx, vy); // Delta angle

			//	if (vecrat(ux,uy,vx,vy) <= -1.0f) da = NSVG_PI;
			//	if (vecrat(ux,uy,vx,vy) >= 1.0f) da = 0;

			if (fs == 0 && da > 0)
			{
				da -= 2 * SvgUtilities::Pi;
			}
			else if (fs == 1 && da < 0)
			{
				da += 2 * SvgUtilities::Pi;
			}

			const SvgTransform transform(cosrx, sinrx, -sinrx, cosrx, cx, cy);
			// Approximate the arc using cubic spline segments.

			// Split arc into max 90 degree segments.
			// The loop assumes an iteration per end point (including start and end), this +1.
			const auto ndivs = static_cast<std::size_t>(std::abs(da) / (SvgUtilities::Pi * 0.5) + 1.0);
			auto hda = (da / T(ndivs)) / T(2.0);

			// Fix for ticket #179: division by 0: avoid cotangens around 0 (infinite)
			if (hda < 1e-3 && hda > -1e-3)
			{
				hda *= 0.5;
			}
			else
			{
				hda = (T(1.0) - std::cos(hda)) / std::sin(hda);
			}

			T kappa = std::abs(T(4.0) / T(3.0) * hda);

			if (da < 0.0)
			{
				kappa = -kappa;
			}

			T tanx;
			T tany;
			T x;
			T y;
			T px = 0;
			T py = 0;
			T ptanx = 0;
			T ptany = 0;
			for (std::size_t i = 0; i <= ndivs; i++)
			{
				const T a = a1 + da * (static_cast<T>(i) / static_cast<T>(ndivs));

				dx = std::cos(a);
				dy = std::sin(a);

				transform.ApplyToPoint(x, y, dx * rx, dy * ry); // position
				transform.ApplyToVector(tanx, tany, -dy * rx * kappa, dx * ry * kappa); // tangent

				if (i > 0)
				{
					CubicBezTo(SvgPoint<T>(px + ptanx, py + ptany), SvgPoint<T>(x - tanx, y - tany), SvgPoint<T>(x, y));
				}

				px = x;
				py = y;
				ptanx = tanx;
				ptany = tany;
			}

			_currentPoint = endpoint;
			_previousControlPointB = endpoint;
		}

		void CommitPath(bool closed)
		{
			if (_curves.empty())
			{
				return;
			}

			if (closed)
			{
				const auto& lastCurve = _curves.back();
				LineTo(lastCurve.GetEnd(), _moveToPoint);
			}

			auto start = _moveToPoint;

			_paths.emplace_back(start, std::move(_curves), closed);
		}

		SvgPathGenerator()
			: _closed(false)
		{
		}

		~SvgPathGenerator() = default;

	private:
		std::vector<SvgPathInstance<T>> _paths;
		std::vector<SvgCubicBezierCurve<T>> _curves;
		SvgPoint<T> _moveToPoint;
		SvgPoint<T> _currentPoint;
		SvgPoint<T> _previousControlPointB;
		bool _closed;

		void LineTo(const SvgPoint<T>& start, const SvgPoint<T>& end)
		{
			const T px = start.GetX();
			const T py = start.GetY();
			const T x = end.GetX();
			const T y = end.GetY();
			const T dx = x - px;
			const T dy = y - py;
			_curves.emplace_back(SvgPoint<T>(px + dx / T(3.0), py + dy / T(3.0)),
								 SvgPoint<T>(x - dx / T(3.0), y - dy / T(3.0)),
								 end);
		}

		static T Square(const T x)
		{
			return x * x;
		}

		static bool IsNumberic(const char c)
		{
			return SvgNumber<T>::IsNumber(c) || c == '+' || c == '-' || c == '.';
		}

		static T VectorMagnitude(const T x, const T y)
		{
			return std::sqrt(x * x + y * y);
		}

		static T VectorCosTheta(const T ux, const T uy, const T vx, const T vy)
		{
			return (ux * vx + uy * vy) / (VectorMagnitude(ux, uy) * VectorMagnitude(vx, vy));
		}

		static T VectorAngle(const T ux, const T uy, const T vx, const T vy)
		{
			T res = VectorCosTheta(ux, uy, vx, vy);
			if (res < -1.0) res = -1.0;
			if (res > 1.0) res = 1.0;
			return ((ux * vy < uy * vx) ? T(-1.0) : T(1.0)) * std::acos(res);
		}

		static std::string_view GetNextNumberView(CharacterStream& stream)
		{
			stream.SkipSpace();
			std::size_t begin = stream.Index();
			std::size_t end = begin;
			bool dotGot = false;
			while (!stream.Eof())
			{
				auto c = stream.Current();
				if (SvgNumber<T>::IsNumber(c))
				{
					stream.Next();
					continue;
				}
				else
				{
					if (c == 'e' || c == 'E')
					{
						if (!stream.Next())
						{
							throw ParseException(
								"Invalid number: expected 'x.xxxe+x' format but there is EOF after 'e'");
						}
						auto sign = stream.Current();
						if (sign != '-' && sign != '+')
						{
							throw ParseException(
								"Invalid number: expected 'x.xxxe+x' format but there no sign after 'e'");
						}
						if (!stream.Next())
						{
							throw ParseException(
								"Invalid number: expected 'x.xxxe+x' format but there is EOF after 'e' sign");
						}

						if (!SvgNumber<T>::IsNumber(stream.Current()))
						{
							throw ParseException(
								"Invalid number: expected 'x.xxxe+x' format but there is no number after 'e' sign");
						}

						while (SvgNumber<T>::IsNumber(stream.Current()) && stream.Next())
						{
							end = stream.Index();
						}
						if (!SvgNumber<T>::IsNumber(stream.Current()))
						{
							end--;
						}
						break;
					}
					else
					{
						if (c == '.')
						{
							// numbers can be separated by next decimal eg: '1.25.05' is '1.25' and '.05'
							if (!dotGot)
							{
								dotGot = true;
								if (!stream.Next())
								{
									throw ParseException(
										"Invalid number: expected 'x.x' format but there is EOF after '.'");
								}
								if (!SvgNumber<T>::IsNumber(stream.Current()))
								{
									throw ParseException(
										"Invalid number: expected 'x.x' format but there is no number after '.'");
								}
								continue;
							}
							else
							{
								end = stream.Index() - 1;
								break;
							}
						}

						// numbers can be separated by next sign eg: '1.25-5.23' is '1.25' and '-5.23'
						if (begin == stream.Index() && (c == '-' || c == '+'))
						{
							stream.Next();
							continue;
						}
						end = stream.Index() - 1;
						break;
					}
				}
			}

			if (stream.Eof())
			{
				end = stream.Index() - 1;
			}
			return stream.GetStringView(begin, end);
		}

		static void ParseAllNumbers(CharacterStream& stream, std::vector<T>& currentNumbers)
		{
			currentNumbers.clear();
			stream.Next();
			while (!stream.Eof())
			{
				stream.SkipSpace();
				currentNumbers.push_back(SvgNumber<T>::ParseNumber(GetNextNumberView(stream)));
				stream.SkipSpace();
				if (IsNumberic(stream.Current()))
				{
					continue;
				}
				if (stream.Current() == ',')
				{
					stream.Next();
				}
				else
				{
					break;
				}
			}
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGPATHPARSER_HPP
