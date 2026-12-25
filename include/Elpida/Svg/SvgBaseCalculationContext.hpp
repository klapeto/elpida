////////////////////////////////////////////////////////////////////////////////
//  Copyright (c) 2026 Ioannis Panagiotopoulos
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <https://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////////////

//
// Created by klapeto on 25/11/26.
//

#ifndef ELPIDA_SVGBASECALCULATIONCONTEXT_HPP
#define ELPIDA_SVGBASECALCULATIONCONTEXT_HPP

#include "Elpida/Svg/SvgViewBox.hpp"

namespace Elpida
{
	template <typename T>
	class SvgBaseCalculationContext
	{
	public:
		[[nodiscard]]
		T GetDpi() const
		{
			return _dpi;
		}

		[[nodiscard]]
		T GetRootFontSize() const
		{
			return _rootFontSize;
		}

		[[nodiscard]]
		virtual const SvgViewBox<T>& GetViewBox() const = 0;

		[[nodiscard]]
		virtual std::string_view GetValue(const std::string_view& name) const
		{
			return {};
		}

		virtual T GetNumber(const std::string_view& name) const
		{
			return 0;
		}

		SvgBaseCalculationContext(T rootFontSize, T dpi)
			: _rootFontSize(rootFontSize), _dpi(dpi)
		{

		}

		virtual ~SvgBaseCalculationContext() = default;
	private:
		T _rootFontSize;
		T _dpi;
	};

}
#endif //ELPIDA_SVGBASECALCULATIONCONTEXT_HPP
