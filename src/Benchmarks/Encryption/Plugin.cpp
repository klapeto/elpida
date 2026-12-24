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
#include "RSADecryptionBenchmark.hpp"
#include "RSAEncryptionBenchmark.hpp"
#include "AESDecryptionBenchmark.hpp"
#include "AESEncryptionBenchmark.hpp"
#include "AesGcmBenchmark.hpp"
#include "EcdsaSignBenchmark.hpp"
#include "Sha256Benchmark.hpp"
#include "ChaCha20Poly1305Benchmark.hpp"

using namespace Elpida;
using namespace Elpida::Benchmarks::Encryption;

ELPIDA_CREATE_BENCHMARK_GROUP_FUNC()
{
	Vector<UniquePtr<Benchmark>> vec;

	vec.emplace_back(new RSAEncryptionBenchmark());
	vec.emplace_back(new RSADecryptionBenchmark());
	vec.emplace_back(new AESEncryptionBenchmark());
	vec.emplace_back(new AESDecryptionBenchmark());
	vec.emplace_back(new AesGcmBenchmark());
	vec.emplace_back(new EcdsaSignBenchmark());
	vec.emplace_back(new Sha256Benchmark());
	vec.emplace_back(new ChaCha20Poly1305Benchmark());

	return new BenchmarkGroup("Encryption benchmarks", std::move(vec));
}

ELPIDA_DESTROY_BENCHMARK_GROUP_FUNC(BenchmarkGroup* ptr)
{
	delete ptr;
}