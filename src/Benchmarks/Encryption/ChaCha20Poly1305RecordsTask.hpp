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

#ifndef ELPIDA_CHACHA20POLY1305RECORDSTASK_HPP
#define ELPIDA_CHACHA20POLY1305RECORDSTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include <openssl/evp.h>

namespace Elpida::Benchmarks::Encryption
{
	class ChaCha20Poly1305RecordsTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		ChaCha20Poly1305RecordsTask() = default;
		ChaCha20Poly1305RecordsTask(const ChaCha20Poly1305RecordsTask&) = delete;
		ChaCha20Poly1305RecordsTask(ChaCha20Poly1305RecordsTask&&) noexcept = delete;
		ChaCha20Poly1305RecordsTask& operator=(const ChaCha20Poly1305RecordsTask&) = delete;
		ChaCha20Poly1305RecordsTask& operator=(ChaCha20Poly1305RecordsTask&&) noexcept = delete;
		~ChaCha20Poly1305RecordsTask() override;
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

#endif //ELPIDA_CHACHA20POLY1305RECORDSTASK_HPP
