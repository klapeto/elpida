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
// Created by klapeto on 7/3/2024.
//

#ifndef ELPIDA_SVGBLENDER_HPP
#define ELPIDA_SVGBLENDER_HPP

#include "Elpida/Svg/SvgBlendMode.hpp"
#include "Elpida/Svg/SvgColor.hpp"

namespace Elpida
{

	template<typename T>
	class SvgBlender final
	{
	public:
		[[nodiscard]]
		T Blend(const T Cb, const T Cs) const
		{
			return _blender(Cb, Cs);
		}

		[[nodiscard]]
		T Blend(const T Cs, const T Cb, const T ab) const
		{
			return (T(SvgColor<T>::MaxValue()) - ab) * Cs + ab * Blend(Cb, Cs);
		}

		[[nodiscard]]
		SvgColor<T> Blend(const SvgColor<T>& Cs, const SvgColor<T>& Cb) const
		{
			return {
				Blend(Cs.R(), Cb.R(), Cb.A()),
				Blend(Cs.G(), Cb.G(), Cb.A()),
				Blend(Cs.B(), Cb.B(), Cb.A()),
				Cs.A()
			};
		}

		explicit SvgBlender(SvgBlendMode mode)
		{
			switch (mode)
			{
			case SvgBlendMode::Normal:
				_blender = Normal;
				break;
			case SvgBlendMode::Multiply:
				_blender = Multiply;
				break;
			case SvgBlendMode::Screen:
				_blender = Screen;
				break;
			case SvgBlendMode::Overlay:
				_blender = Overlay;
				break;
			case SvgBlendMode::Darken:
				_blender = Darken;
				break;
			case SvgBlendMode::Lighten:
				_blender = Lighten;
				break;
			case SvgBlendMode::ColorDodge:
				_blender = ColorDodge;
				break;
			case SvgBlendMode::ColorBurn:
				_blender = ColorBurn;
				break;
			case SvgBlendMode::HardLight:
				_blender = HardLight;
				break;
			case SvgBlendMode::SoftLight:
				_blender = SoftLight;
				break;
			case SvgBlendMode::Difference:
				_blender = Difference;
				break;
			case SvgBlendMode::Exclusion:
				_blender = Exclusion;
				break;
			default:
				_blender = Normal;
			}
		}

	private:
		using Blender = T (*)(T, T);
		Blender _blender;

		static T ClampColor(T color)
		{
			if (color > SvgColor<T>::MaxValue()) color = SvgColor<T>::MaxValue();
			if (color < SvgColor<T>::MinValue()) color = SvgColor<T>::MinValue();
			return color;
		}

		static T Normal(T Cb, T Cs)
		{
			return ClampColor(Cs);
		}

		static T Multiply(T Cb, T Cs)
		{
			return ClampColor(Cb * Cs);
		}

		static T Screen(T Cb, T Cs)
		{
			return ClampColor(Cb + Cs - (Cb * Cs));
		}

		static T HardLight(T Cb, T Cs)
		{
			if (Cs <= SvgColor<T>::HalfValue())
			{
				return Multiply(Cb, 2 * Cs);
			}
			else
			{
				return Screen(Cb, (2 * Cs) - T(SvgColor<T>::MaxValue()));
			}
		}

		static T Overlay(T Cb, T Cs)
		{
			return HardLight(Cs, Cb);
		}

		static T Darken(T Cb, T Cs)
		{
			return ClampColor(std::min(Cs, Cb));
		}

		static T Lighten(T Cb, T Cs)
		{
			return ClampColor(std::max(Cs, Cb));
		}

		static T ColorDodge(T Cb, T Cs)
		{
			if (Cb == SvgColor<T>::MinValue())
			{
				return SvgColor<T>::MinValue();
			}
			else if (Cs == SvgColor<T>::MaxValue())
			{
				return SvgColor<T>::MaxValue();
			}
			else
			{
				return ClampColor(std::min(T(SvgColor<T>::MaxValue()), Cb / (T(SvgColor<T>::MaxValue()) - Cs)));
			}
		}

		static T ColorBurn(T Cb, T Cs)
		{
			if (Cb == SvgColor<T>::MaxValue())
			{
				return SvgColor<T>::MaxValue();
			}
			else if (Cs == SvgColor<T>::MinValue())
			{
				return SvgColor<T>::MinValue();
			}
			else
			{
				return ClampColor(T(SvgColor<T>::MaxValue()) - std::min(T(SvgColor<T>::MaxValue()), (T(SvgColor<T>::MaxValue()) - Cb) / Cs));
			}
		}

		static T SoftLight(T Cb, T Cs)
		{
			auto d = [](T c)
			{
				if (c <= SvgColor<T>::QuarterValue())
				{
					return ((16 * c - 12) * c + 4) * c;
				}
				else
				{
					return std::sqrt(c);
				}
			};

			if (Cs <= 0.5)
			{
				return ClampColor(Cb - (T(SvgColor<T>::MaxValue()) - 2 * Cs) * Cb * (T(SvgColor<T>::MaxValue()) - Cb));
			}
			else
			{
				return ClampColor(Cb + (2 * Cs - T(SvgColor<T>::MaxValue())) * (d(Cb) - Cb));
			}
		}

		static T Difference(T Cb, T Cs)
		{
			return ClampColor(std::abs(Cb - Cs));
		}

		static T Exclusion(T Cb, T Cs)
		{
			return ClampColor(Cb + Cs - 2 * Cb * Cs);
		}
	};

} // Elpida

#endif //ELPIDA_SVGBLENDER_HPP
