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

#ifndef ELPIDA_SVG_SVGTRANSFORM_HPP
#define ELPIDA_SVG_SVGTRANSFORM_HPP

#include <cmath>
#include <string_view>
#include <Elpida/Svg/SvgUtilities.hpp>
#include "Elpida/Svg/SvgNumber.hpp"

namespace Elpida
{
	template <typename T>
	class SvgTransform final
	{
	public:
		/*
		 * 	A C E
		 *  B D F
		 *  0 0 1
		 */

		enum Matrix
		{
			A, B, C, D, E, F
		};

		[[nodiscard]]
		bool IsIdentity() const
		{
			return t[A] == 1.0
				&& t[B] == 0.0
				&& t[C] == 0.0
				&& t[D] == 1.0
				&& t[E] == 0.0
				&& t[F] == 0.0;
		}

		SvgTransform& Translate(const T tx, const T ty)
		{
			SvgTransform transform;
			transform.SetTranslation(tx, ty);
			PreMultiply(transform);
			return *this;
		}

		SvgTransform& Scale(const T sx, const T sy)
		{
			SvgTransform transform;
			transform.SetScale(sx, sy);
			PreMultiply(transform);
			return *this;
		}

		SvgTransform& RotateRadians(const T radians)
		{
			SvgTransform transform;
			transform.SetRotation(radians);
			PreMultiply(transform);
			return *this;
		}

		SvgTransform& RotateDegrees(const T degrees)
		{
			return RotateRadians(degrees / T(180.0) * SvgUtilities::Pi);
		}

		SvgTransform& SkewX(const T angle)
		{
			SvgTransform transform;
			transform.SetSkewX(angle);
			PreMultiply(transform);
			return *this;
		}

		SvgTransform& SkewY(const T angle)
		{
			SvgTransform transform;
			transform.SetSkewY(angle);
			PreMultiply(transform);
			return *this;
		}

		T operator[](const std::size_t i) const
		{
			return t[i];
		}

		void AsIdentity()
		{
			t[A] = 1.0;
			t[B] = 0.0;
			t[C] = 0.0;
			t[D] = 1.0;
			t[E] = 0.0;
			t[F] = 0.0;
		}

		void SetTranslation(const T tx, const T ty)
		{
			t[A] = 1.0;
			t[B] = 0.0;
			t[C] = 0.0;
			t[D] = 1.0;
			t[E] = tx;
			t[F] = ty;
		}

		void SetScale(const T sx, const T sy)
		{
			t[A] = sx;
			t[B] = 0.0;
			t[C] = 0.0;
			t[D] = sy;
			t[E] = 0.0;
			t[F] = 0.0;
		}

		void SetSkewX(const T a)
		{
			t[A] = 1.0;
			t[B] = 0.0;
			t[C] = std::tan(a);
			t[D] = 1.0;
			t[E] = 0.0;
			t[F] = 0.0;
		}

		void SetSkewY(const T a)
		{
			t[A] = 1.0;
			t[B] = std::tan(a);
			t[C] = 0.0;
			t[D] = 1.0;
			t[E] = 0.0;
			t[F] = 0.0;
		}

		void SetRotation(const T a)
		{
			const T cs = std::cos(a);
			const T sn = std::sin(a);

			t[A] = cs;
			t[B] = sn;
			t[C] = -sn;
			t[D] = cs;
			t[E] = 0.0;
			t[F] = 0.0;
		}

		void Multiply(const SvgTransform& other)
		{
			const auto& o = other.t;

			const auto a = t[A] * o[A] + t[C] * o[B];
			const auto c = t[A] * o[C] + t[C] * o[D];
			const auto e = t[A] * o[E] + t[C] * o[F] + t[E];
			const auto b = t[B] * o[A] + t[D] * o[B];
			const auto d = t[B] * o[C] + t[D] * o[D];
			const auto f = t[B] * o[E] + t[D] * o[F] + t[F];

			t[A] = a;
			t[B] = b;
			t[C] = c;
			t[D] = d;
			t[E] = e;
			t[F] = f;
		}

		void PreMultiply(const SvgTransform& other)
		{
			// TODO: non copy version
			auto copy = other;
			copy.Multiply(*this);
			*this = copy;
		}

		void Inverse(const SvgTransform& other)
		{
			const T det = other.t[0] * other.t[3] - other.t[2] * other.t[1];
			if (det > -1e-6 && det < 1e-6)
			{
				AsIdentity();
				return;
			}
			const T invdet = T(1.0) / det;
			t[0] = other.t[3] * invdet;
			t[2] = -other.t[2] * invdet;
			t[4] = (other.t[2] * other.t[5] - other.t[3] * other.t[4]) * invdet;
			t[1] = -other.t[1] * invdet;
			t[3] = other.t[0] * invdet;
			t[5] = (other.t[1] * other.t[4] - other.t[0] * other.t[5]) * invdet;
		}

		void ApplyToPoint(T& x, T& y) const
		{
			const auto tx = t[A] * x + t[C] * y + t[E];
			const auto ty = t[B] * x + t[D] * y + t[F];
			x = tx;
			y = ty;
		}

		void ApplyToPoint(T& dx, T& dy, const T x, const T y) const
		{
			dx = x * t[0] + y * t[2] + t[4];
			dy = x * t[1] + y * t[3] + t[5];
		}

		void ApplyToVector(T& dx, T& dy, const T x, const T y) const
		{
			dx = x * t[0] + y * t[2];
			dy = x * t[1] + y * t[3];
		}

		SvgTransform()
			: t{1.0, 0.0, 0.0, 1.0, 0.0, 0.0}
		{
		}

		explicit SvgTransform(T values[6])
			: t{values[0], values[1], values[2], values[3], values[4], values[5]}
		{
		}

		explicit SvgTransform(const T a, const T b, const T c, const T d, const T e,
							  const T f)
			: t{a, b, c, d, e, f}
		{
		}

		explicit SvgTransform(std::string_view view)
			: t{1.0, 0.0, 0.0, 1.0, 0.0, 0.0}
		{
			try
			{
				CharacterStream stream(view);

				while (!stream.Eof())
				{
					SvgTransform transform;
					stream.SkipSpace();

					switch (stream.Current())
					{
					case 'r':
						if (!stream.ConsumeNextChars("rotate"))
						{
							throw ParseException("Unexpected character: expected 'matrix'");
						}
						{
							T angle;
							if (!ParseNextNumber(stream, angle))
							{
								throw ParseException("Unexpected Eof: Expected rotate(angle)");
							}
							T x, y;
							bool translate = ParseNextNumber(stream, x) && ParseNextNumber(stream, y);
							if (translate)
							{
								transform.Translate(-x, -y);
							}
							transform.RotateDegrees(angle);
							if (translate)
							{
								transform.Translate(x, y);
							}

							stream.SkipSpace();
							if (stream.Current() != ')')
							{
								throw ParseException(
									"Unexpected Eof: Expected rotate(...). Expected ')' as final character");
							}
						}
						break;
					case 'm':
						if (!stream.ConsumeNextChars("matrix"))
						{
							throw ParseException("Unexpected character: expected 'matrix'");
						}
						{
							T t[6];
							ParseTransformationValues(stream, t);
							transform = SvgTransform(t);
						}
						break;
					case 't':
						if (!stream.ConsumeNextChars("translate"))
						{
							throw ParseException("Unexpected character: expected 'translate'");
						}
						{
							T tx, ty;
							if (!ParseNextNumber(stream, tx))
							{
								throw ParseException("Unexpected Eof: Expected translate(sx,sy)");
							}
							if (!ParseNextNumber(stream, ty))
							{
								ty = 0.0;
							}
							transform.SetTranslation(tx, ty);

							stream.SkipSpace();
							if (stream.Current() != ')')
							{
								throw ParseException(
									"Unexpected Eof: Expected translate(sx,sy). Expected ')' as final character");
							}
						}
						break;
					case 's':
						if (!stream.Next())
						{
							throw ParseException("Unexpected EOF: expected 'scale' or 'skewX' or 'skewY'");
						}
						if (stream.Current() == 'c')
						{
							if (!stream.ConsumeNextChars("cale"))
							{
								throw ParseException("Unexpected character: expected 'scale'");
							}

							T sx, sy;
							if (!ParseNextNumber(stream, sx))
							{
								throw ParseException("Unexpected Eof: Expected scale(sx,sy)");
							}
							if (!ParseNextNumber(stream, sy))
							{
								sy = sx;
							}
							transform.SetScale(sx, sy);
							stream.SkipSpace();
							if (stream.Current() != ')')
							{
								throw ParseException(
									"Unexpected Eof: Expected scale(sx,sy). Expected ')' as final character");
							}
						}
						else if (stream.Current() == 'k')
						{
							if (!stream.ConsumeNextChars("kew"))
							{
								throw ParseException("Unexpected character: expected 'skewX' or 'skewY'");
							}
							switch (stream.Current())
							{
							case 'X':
								{
									stream.Next();
									T t[1];
									ParseTransformationValues(stream, t);
									transform.SetSkewX(t[0]);
								}
								break;
							case 'Y':
								{
									stream.Next();
									T t[1];
									ParseTransformationValues(stream, t);
									transform.SetSkewY(t[0]);
								}
								break;
							default:
								throw ParseException("Unexpected character: expected 'skewX' or 'skewY'");
							}
						}
						else
						{
							throw ParseException("Unexpected character: expected 'scale' or 'skewX' or 'skewY'");
						}
						break;
					default:
						throw ParseException(
							"Unexpected character: expected 'scale' or 'skewX' or 'skewY' or 'matrix'");
					}
					stream.Next();
					stream.SkipSpace();
					PreMultiply(transform);
				}
			}
			catch (const ParseException&)
			{
				AsIdentity();
			}
		}

		SvgTransform(const SvgTransform&) = default;
		SvgTransform& operator=(const SvgTransform&) = default;
		~SvgTransform() = default;

	private:
		T t[6];

		template <std::size_t N>
		static void ParseTransformationValues(CharacterStream& stream, T (&values)[N])
		{
			std::size_t i = 0;
			while (!stream.Eof())
			{
				stream.SkipSpace();
				auto c = stream.Current();

				if (c == ')')
				{
					return;
				}

				if (c == '(' || c == ',')
				{
					stream.Next();
				}
				stream.SkipSpace();

				if (i == N) throw ParseException("Transforms must have max 6 comma separated numbers");
				values[i++] = SvgNumber<T>::ParseNumber(stream);
			}
			if (i != N - 1)
			{
				throw ParseException("Transform expected " + std::to_string(N) + " numbers");
			}
		}

		static bool ParseNextNumber(CharacterStream& stream, T& value)
		{
			while (!stream.Eof())
			{
				stream.SkipSpace();
				auto c = stream.Current();

				if (c == ')')
				{
					return false;
				}

				if (c == '(' || c == ',')
				{
					stream.Next();
				}
				stream.SkipSpace();

				value = SvgNumber<T>::ParseNumber(stream);
				return true;
			}
			return false;
		}
	};
} // Elpida

#endif //ELPIDA_SVG_SVGTRANSFORM_HPP
