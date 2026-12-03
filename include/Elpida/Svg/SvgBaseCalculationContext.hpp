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
