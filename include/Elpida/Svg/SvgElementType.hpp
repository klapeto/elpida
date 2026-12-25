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
