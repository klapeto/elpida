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
// Created by klapeto on 11/3/2023.
//

#ifndef ELPIDA_MODULEEXPORTS_HPP_
#define ELPIDA_MODULEEXPORTS_HPP_

#include "Elpida/Core/Config.hpp"
#include "Elpida/Core/BenchmarkGroup.hpp"
#include <memory>

#define ELPIDA_CREATE_BENCHMARK_GROUP_PTR BenchmarkGroup* (*)()
#define ELPIDA_CREATE_BENCHMARK_GROUP_NAME CreateBenchmarkGroup
#define ELPIDA_CREATE_BENCHMARK_GROUP_FUNC extern "C" ELPIDA_EXPORT Elpida::BenchmarkGroup* ELPIDA_STDCALL ELPIDA_CREATE_BENCHMARK_GROUP_NAME
#define ELPIDA_CREATE_BENCHMARK_GROUP_DECL ELPIDA_CREATE_BENCHMARK_GROUP_FUNC()
#define ELPIDA_CREATE_BENCHMARK_GROUP_NAME_STRING "CreateBenchmarkGroup"

#define ELPIDA_DESTROY_BENCHMARK_GROUP_NAME DestroyBenchmarkGroup
#define ELPIDA_DESTROY_BENCHMARK_GROUP_FUNC extern "C" ELPIDA_EXPORT void ELPIDA_STDCALL ELPIDA_DESTROY_BENCHMARK_GROUP_NAME
#define ELPIDA_DESTROY_BENCHMARK_GROUP_DECL ELPIDA_DESTROY_BENCHMARK_GROUP_FUNC(BenchmarkGroup*)
#define ELPIDA_DESTROY_BENCHMARK_GROUP_NAME_STRING "DestroyBenchmarkGroup"

#endif //ELPIDA_MODULEEXPORTS_HPP_
