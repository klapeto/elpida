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

#ifndef ELPIDA_ECDSASIGNTASK_HPP
#define ELPIDA_ECDSASIGNTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include <openssl/evp.h>
#include <vector>

namespace Elpida::Benchmarks::Encryption
{
	class EcdsaSignTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		EcdsaSignTask() = default;
		EcdsaSignTask(const EcdsaSignTask&) = delete;
		EcdsaSignTask(EcdsaSignTask&&) noexcept = delete;
		EcdsaSignTask& operator=(const EcdsaSignTask&) = delete;
		EcdsaSignTask& operator=(EcdsaSignTask&&) noexcept = delete;
		~EcdsaSignTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _input;
		EVP_PKEY* _key = nullptr;
		std::vector<unsigned char> _message;
		std::vector<unsigned char> _signature;

	};
} // Elpida::Benchmarks::Encryption

#endif //ELPIDA_ECDSASIGNTASK_HPP
