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

#include "EcdsaSignTask.hpp"
#include "Utilities.hpp"

#include <cstring>

namespace Elpida::Benchmarks::Encryption
{
	EcdsaSignTask::~EcdsaSignTask()
	{
		EVP_PKEY_free(_key);
	}

	void EcdsaSignTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);

		// A new key: the time of a P-256 signature does not depend on the key
		_key = EVP_PKEY_Q_keygen(nullptr, nullptr, "EC", "P-256");
		if (_key == nullptr)
		{
			Utilities::ThrowOpenSSLError("Failed to generate the key: ");
		}

		// What a TLS 1.3 server signs in its CertificateVerify message: 64 spaces, the context string, a zero byte
		// and the hash of the handshake so far (a fixed value here)
		static const char Context[] = "TLS 1.3, server CertificateVerify";
		_message.assign(64, 0x20);
		_message.insert(_message.end(), Context, Context + sizeof(Context));
		for (unsigned char i = 0; i < 32; ++i)
		{
			_message.push_back(static_cast<unsigned char>(i * 37 + 11));
		}
		_signature.resize(EVP_PKEY_get_size(_key));
	}

	SharedPtr<AbstractTaskData> EcdsaSignTask::Finalize()
	{
		return std::move(_input);
	}

	Size EcdsaSignTask::GetProcessedDataSize() const
	{
		return 1;
	}

	void EcdsaSignTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			EVP_MD_CTX* context = EVP_MD_CTX_new();
			std::size_t length = _signature.size();
			const bool ok = context != nullptr
							&& EVP_DigestSignInit(context, nullptr, EVP_sha256(), nullptr, _key) == 1
							&& EVP_DigestSign(context, _signature.data(), &length, _message.data(), _message.size()) == 1;
			EVP_MD_CTX_free(context);
			if (!ok)
			{
				Utilities::ThrowOpenSSLError("Failed to sign: ");
			}
		});
	}

	TaskInfo EcdsaSignTask::DoGetInfo() const
	{
		return {
				"ECDSA P-256 signing",
				"Signs a TLS 1.3 CertificateVerify message with ECDSA over P-256 and SHA-256",
				"Signatures",
				"The rate of signing",
				ResultType::Throughput
		};
	}

	Size EcdsaSignTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> EcdsaSignTask::DoDuplicate() const
	{
		return std::make_unique<EcdsaSignTask>();
	}
} // Elpida::Benchmarks::Encryption
