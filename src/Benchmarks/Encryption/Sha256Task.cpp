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

#include "Sha256Task.hpp"
#include "Utilities.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <openssl/evp.h>

namespace Elpida::Benchmarks::Encryption
{
	Sha256Task::~Sha256Task() = default;

	void Sha256Task::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
	}

	SharedPtr<AbstractTaskData> Sha256Task::Finalize()
	{
		return std::move(_input);
	}

	Size Sha256Task::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void Sha256Task::DoRunImpl(const CancellationToken& cancellationToken)
	{
		const auto data = _input->GetData();
		const auto size = _input->GetSize();
		Exec([&]()
		{
			unsigned int length = 0;
			if (EVP_Digest(data, size, _digest, &length, EVP_sha256(), nullptr) != 1)
			{
				Utilities::ThrowOpenSSLError("Failed to hash: ");
			}
			DoNotOptimize(_digest);
		});
	}

	TaskInfo Sha256Task::DoGetInfo() const
	{
		return {
				"SHA-256",
				"Computes the SHA-256 digest of the data",
				"B",
				"The rate of hashing",
				ResultType::Throughput
		};
	}

	Size Sha256Task::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> Sha256Task::DoDuplicate() const
	{
		return std::make_unique<Sha256Task>();
	}
} // Elpida::Benchmarks::Encryption
