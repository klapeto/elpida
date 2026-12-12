/*
 *  Copyright (c) 2026  Ioannis Panagiotopoulos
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

#ifndef ELPIDA_EMBEDDEDDOCUMENTS_HPP
#define ELPIDA_EMBEDDEDDOCUMENTS_HPP

#include <cstddef>

namespace Elpida::Benchmarks::Web
{
	// The real-world inputs of the web benchmarks, embedded at build time from Assets/ (see Assets/README.md)

	// Document sets: document i is [NAME_OFFSETS[i], NAME_OFFSETS[i + 1]) of NAME (EmbedFileSet.cmake)
	extern const unsigned char JsonDocuments[];
	extern const std::size_t JsonDocuments_OFFSETS[];
	extern const std::size_t JsonDocuments_COUNT;
	extern const unsigned char XmlDocuments[];
	extern const std::size_t XmlDocuments_OFFSETS[];
	extern const std::size_t XmlDocuments_COUNT;

	extern const unsigned char RegexBenchmarkText[];
	extern const std::size_t RegexBenchmarkText_SIZE;
} // Elpida

#endif //ELPIDA_EMBEDDEDDOCUMENTS_HPP
