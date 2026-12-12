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

#ifndef ELPIDA_AESGCMRECORDSTASK_HPP
#define ELPIDA_AESGCMRECORDSTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include <openssl/evp.h>

namespace Elpida::Benchmarks::Encryption
{
	class AesGcmRecordsTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		AesGcmRecordsTask() = default;
		AesGcmRecordsTask(const AesGcmRecordsTask&) = delete;
		AesGcmRecordsTask(AesGcmRecordsTask&&) noexcept = delete;
		AesGcmRecordsTask& operator=(const AesGcmRecordsTask&) = delete;
		AesGcmRecordsTask& operator=(AesGcmRecordsTask&&) noexcept = delete;
		~AesGcmRecordsTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr std::size_t RecordSize = 16384;
		static constexpr std::size_t TagSize = 16;

		SharedPtr<AbstractTaskData> _input;
		SharedPtr<AbstractTaskData> _output;
		EVP_CIPHER_CTX* _context = nullptr;

	};
} // Elpida::Benchmarks::Encryption

#endif //ELPIDA_AESGCMRECORDSTASK_HPP
