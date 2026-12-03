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

#ifndef ELPIDA_SVGCOMPOSITOR_HPP
#define ELPIDA_SVGCOMPOSITOR_HPP

#include "Elpida/Svg/SvgColor.hpp"
#include "Elpida/Svg/SvgCompositingMode.hpp"

namespace Elpida
{
	template <typename  T>
	class SvgCompositor
	{
	public:
		[[nodiscard]]
		T Composite(const T as, const T Cs, const T ab, const T Cb) const
		{
			return _compositor(as, Cs, ab, Cb);
		}

		[[nodiscard]]
		SvgColor<T> Composite(const SvgColor<T>& Cs, const SvgColor<T>& Cb) const
		{
			return {
				Composite(Cs.A(), Cs.R(), Cb.A(), Cb.R()),
				Composite(Cs.A(), Cs.G(), Cb.A(), Cb.G()),
				Composite(Cs.A(), Cs.B(), Cb.A(), Cb.B()),
				Composite(Cs.A(), 1.0, Cb.A(), 1.0)
			};
		}

		explicit SvgCompositor(SvgCompositingMode mode)
		{
			switch (mode)
			{
			case SvgCompositingMode::Clear:
				_compositor = Clear;
				break;
			case SvgCompositingMode::Copy:
				_compositor = Copy;
				break;
			case SvgCompositingMode::Destination:
				_compositor = Destination;
				break;
			case SvgCompositingMode::SourceOver:
				_compositor = SourceOver;
				break;
			case SvgCompositingMode::DestinationOver:
				_compositor = DestinationOver;
				break;
			case SvgCompositingMode::SourceIn:
				_compositor = SourceIn;
				break;
			case SvgCompositingMode::DestinationIn:
				_compositor = DestinationIn;
				break;
			case SvgCompositingMode::SourceOut:
				_compositor = SourceOut;
				break;
			case SvgCompositingMode::DestinationOut:
				_compositor = DestinationOut;
				break;
			case SvgCompositingMode::SourceAtop:
				_compositor = SourceAtop;
				break;
			case SvgCompositingMode::DestinationAtop:
				_compositor = DestinationAtop;
				break;
			case SvgCompositingMode::Xor:
				_compositor = Xor;
				break;
			case SvgCompositingMode::Lighter:
				_compositor = Lighter;
				break;
			default:
				_compositor = SourceOver;
			}
		}

	private:
		using Compositor = T (*)(T, T, T, T);
		Compositor _compositor;

		static T Composite(const T as, const T Cs, const T ab, const T Cb, const T Fa, const T Fb)
		{
			return (as * Fa * Cs) + (ab * Fb * Cb);
		}

		static T Clear(T as, T Cs, T ab, T Cb)
		{
			return 0.0;
		}

		static T Copy(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, 1.0, 0.0);
		}

		static T Destination(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, 0.0, 1.0);
		}

		static T SourceOver(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, 1.0, T(1.0) - as);
		}

		static T DestinationOver(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, T(1.0) - ab, 1.0);
		}

		static T SourceIn(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, ab, 0.0);
		}

		static T DestinationIn(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, 0.0, as);
		}

		static T SourceOut(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, T(1.0) - ab, 0.0);
		}

		static T DestinationOut(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, 0.0, T(1.0) - as);
		}

		static T SourceAtop(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, ab, T(1.0) - as);
		}

		static T DestinationAtop(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, T(1.0) - ab, as);
		}

		static T Xor(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, T(1.0) - ab, T(1.0) - as);
		}

		static T Lighter(const T as, const T Cs, const T ab, const T Cb)
		{
			return Composite(as, Cs, ab, Cb, 1.0, 1.0);
		}
	};
} // Elpida

#endif //ELPIDA_SVGCOMPOSITOR_HPP
