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

#include "ChaCha20Poly1305RecordsTask.hpp"
#include "Utilities.hpp"

#include "Elpida/Core/RawTaskData.hpp"

#include <cstring>
#include <cstdint>

namespace Elpida::Benchmarks::Encryption
{
	// A fixed key: the time of ChaCha20-Poly1305 does not depend on the key or the data
	static const unsigned char Key[32] = {
			0x3c, 0x9a, 0x51, 0x07, 0xe2, 0x6b, 0x84, 0x1d, 0xf0, 0x25, 0xc8, 0x73, 0x4e, 0xb9, 0x16, 0xad,
			0x62, 0xd7, 0x0e, 0x95, 0x38, 0xcf, 0x41, 0xfa, 0x8b, 0x14, 0x6d, 0xe0, 0x57, 0x22, 0xbe, 0x09
	};

	ChaCha20Poly1305RecordsTask::~ChaCha20Poly1305RecordsTask()
	{
		EVP_CIPHER_CTX_free(_context);
	}

	void ChaCha20Poly1305RecordsTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		const auto records = (_input->GetSize() + RecordSize - 1) / RecordSize;
		_output = std::make_shared<RawTaskData>(_input->GetAllocator());
		_output->Allocate(_input->GetSize() + records * TagSize);

		_context = EVP_CIPHER_CTX_new();
		if (_context == nullptr || EVP_EncryptInit_ex(_context, EVP_chacha20_poly1305(), nullptr, Key, nullptr) != 1)
		{
			Utilities::ThrowOpenSSLError("Failed to initialize encryption: ");
		}
	}

	SharedPtr<AbstractTaskData> ChaCha20Poly1305RecordsTask::Finalize()
	{
		return std::move(_output);
	}

	Size ChaCha20Poly1305RecordsTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void ChaCha20Poly1305RecordsTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		const auto input = _input->GetData();
		const auto size = _input->GetSize();
		const auto output = _output->GetData();
		const auto context = _context;
		Exec([&]()
		{
			// As TLS 1.3 sends data: records of up to 16 KB, each with its own nonce (the sequence number), the record
			// header as associated data and a 16-byte tag after the ciphertext
			std::uint64_t sequence = 0;
			auto out = output;
			for (std::size_t offset = 0; offset < size; offset += RecordSize, ++sequence)
			{
				const int length = static_cast<int>(size - offset < RecordSize ? size - offset : RecordSize);
				unsigned char nonce[12] = { 0x5a, 0x11, 0x0c, 0x42 };
				for (int i = 0; i < 8; ++i)
				{
					nonce[4 + i] = static_cast<unsigned char>(sequence >> (56 - 8 * i));
				}
				const int recordLength = length + static_cast<int>(TagSize);
				const unsigned char header[5] = { 23, 3, 3, static_cast<unsigned char>(recordLength >> 8),
												  static_cast<unsigned char>(recordLength) };
				int written = 0;
				if (EVP_EncryptInit_ex(context, nullptr, nullptr, nullptr, nonce) != 1
					|| EVP_EncryptUpdate(context, nullptr, &written, header, sizeof(header)) != 1
					|| EVP_EncryptUpdate(context, out, &written, input + offset, length) != 1
					|| EVP_EncryptFinal_ex(context, out + written, &written) != 1
					|| EVP_CIPHER_CTX_ctrl(context, EVP_CTRL_AEAD_GET_TAG, TagSize, out + length) != 1)
				{
					Utilities::ThrowOpenSSLError("Failed to encrypt: ");
				}
				out += recordLength;
			}
		});
	}

	TaskInfo ChaCha20Poly1305RecordsTask::DoGetInfo() const
	{
		return {
				"ChaCha20-Poly1305 encryption",
				"Encrypts data with ChaCha20-Poly1305 in 16 KB records, as TLS 1.3 does",
				"B",
				"The rate of encryption",
				ResultType::Throughput
		};
	}

	Size ChaCha20Poly1305RecordsTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> ChaCha20Poly1305RecordsTask::DoDuplicate() const
	{
		return std::make_unique<ChaCha20Poly1305RecordsTask>();
	}
} // Elpida::Benchmarks::Encryption
