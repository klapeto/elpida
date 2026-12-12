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
// Created by klapeto on 11/4/2023.
//

#include "Elpida/Core/BenchmarkGroup.hpp"
#include "Elpida/Core/Config.hpp"
#include "Elpida/Core/Vector.hpp"
#include "Elpida/Core/UniquePtr.hpp"
#include "Elpida/Core/ModuleExports.hpp"
#include "CalculateFFTInPlaceBenchmark.hpp"
#include "DynamicMatrixMultiplicationBenchmark.hpp"
#include "MatrixMultiplication32Benchmark.hpp"
#include "MatrixInverse4Benchmark.hpp"
#include "NBodyBenchmark.hpp"
#include "SpectrogramBenchmark.hpp"
#include "PhysicsSimulationBenchmark.hpp"
#include "RouteFindingBenchmark.hpp"

using namespace Elpida;
using namespace Elpida::Benchmarks::Math;

ELPIDA_CREATE_BENCHMARK_GROUP_FUNC()
{
	Vector<UniquePtr<Benchmark>> vec;

	vec.push_back(std::make_unique<CalculateFFTInPlaceBenchmark>());
	vec.push_back(std::make_unique<DynamicMatrixMultiplicationBenchmark>());
	vec.push_back(std::make_unique<MatrixMultiplication32Benchmark>());
	vec.push_back(std::make_unique<MatrixInverse4Benchmark>());
	vec.push_back(std::make_unique<NBodyBenchmark>());
	vec.push_back(std::make_unique<SpectrogramBenchmark>());
	vec.push_back(std::make_unique<PhysicsSimulationBenchmark>());
	vec.push_back(std::make_unique<RouteFindingBenchmark>());

	return new BenchmarkGroup("Math benchmarks", std::move(vec));
}

ELPIDA_DESTROY_BENCHMARK_GROUP_FUNC(BenchmarkGroup* ptr)
{
	delete ptr;
}