//
// Created by klapeto on 28/11/26.
//

#ifndef ELPIDA_SVGSHAPETYPE_HPP
#define ELPIDA_SVGSHAPETYPE_HPP

namespace Elpida
{
	enum class SvgElementType
	{
		NonRenderable,
		Svg,
		Group,
		Path,
		Rectangle,
		Circle,
		Ellipse,
		Line,
		Use,
		Gradient,
		ClipPath
	};
}

#endif //ELPIDA_SVGSHAPETYPE_HPP
