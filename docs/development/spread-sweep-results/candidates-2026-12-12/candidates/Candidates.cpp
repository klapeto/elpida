// TEST-ONLY candidate benchmarks (out/claude/src-cand, never in the repository). One MicroTask runs one workload;
// inputs are read from $ELPIDA_CAND_DIR at Prepare. Index = workload (see Plugin.cpp).
#include "Elpida/Core/Benchmark.hpp"
#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Optimization.hpp"

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <png.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <memory>

namespace Elpida::Benchmarks::Candidates
{
	static std::vector<unsigned char> ReadInput(const char* name)
	{
		const char* dir = std::getenv("ELPIDA_CAND_DIR");
		std::string path = std::string(dir ? dir : ".") + "/" + name;
		FILE* f = std::fopen(path.c_str(), "rb");
		if (!f) throw ElpidaException("cannot open ", path);
		std::vector<unsigned char> data;
		unsigned char buf[65536];
		std::size_t n;
		while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.insert(data.end(), buf, buf + n);
		std::fclose(f);
		return data;
	}

	static void Check(bool ok, const char* what)
	{
		if (!ok) throw ElpidaException("OpenSSL failed: ", what);
	}

	struct Workload
	{
		virtual ~Workload() = default;
		virtual void Iterate() = 0;
		virtual std::size_t Bytes() const = 0;	// processed per iteration (1 for operations)
	};

	struct Sha256 : Workload
	{
		std::vector<unsigned char> in = ReadInput("files.tar");
		unsigned char md[32];
		void Iterate() override
		{
			unsigned int len;
			Check(EVP_Digest(in.data(), in.size(), md, &len, EVP_sha256(), nullptr) == 1, "digest");
			DoNotOptimize(md);
		}
		std::size_t Bytes() const override { return in.size(); }
	};

	// Whole input in one call (as the current AES benchmarks), mode chosen by cipher
	struct CbcEncrypt : Workload
	{
		std::vector<unsigned char> in = ReadInput("files.tar"), out = std::vector<unsigned char>(in.size() + 32);
		unsigned char key[32] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32 };
		unsigned char iv[16] = { 0xdb, 0x57, 0x0b, 0x26, 0xda, 0x59, 0x54, 0x0d, 0x6e, 0xb7, 0x89, 0xbc, 0xa1, 0x4c, 0x20, 0xa2 };
		void Iterate() override
		{
			EVP_CIPHER_CTX* c = EVP_CIPHER_CTX_new();
			int n1 = 0, n2 = 0;
			Check(EVP_EncryptInit_ex(c, EVP_aes_256_cbc(), nullptr, key, iv) == 1, "init");
			Check(EVP_EncryptUpdate(c, out.data(), &n1, in.data(), (int)in.size()) == 1, "update");
			Check(EVP_EncryptFinal_ex(c, out.data() + n1, &n2) == 1, "final");
			EVP_CIPHER_CTX_free(c);
		}
		std::size_t Bytes() const override { return in.size(); }
	};

	// TLS 1.3-like: 16 KB records, each with its own nonce, 5 bytes of associated data and a 16-byte tag
	struct AeadRecords : Workload
	{
		const EVP_CIPHER* cipher;
		std::vector<unsigned char> in = ReadInput("files.tar"), out = std::vector<unsigned char>(in.size() + 64);
		unsigned char key[32] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32 };
		unsigned char tag[16];
		EVP_CIPHER_CTX* c = EVP_CIPHER_CTX_new();
		explicit AeadRecords(const EVP_CIPHER* cipher) : cipher(cipher)
		{
			Check(EVP_EncryptInit_ex(c, cipher, nullptr, key, nullptr) == 1, "init");
		}
		~AeadRecords() override { EVP_CIPHER_CTX_free(c); }
		void Iterate() override
		{
			const std::size_t record = 16384;
			std::uint64_t seq = 0;
			for (std::size_t off = 0; off < in.size(); off += record, ++seq)
			{
				const int len = (int)std::min(record, in.size() - off);
				unsigned char nonce[12] = { 0x5a, 0x11, 0x0c, 0x42 };
				std::memcpy(nonce + 4, &seq, 8);
				unsigned char aad[5] = { 23, 3, 3, (unsigned char)((len + 16) >> 8), (unsigned char)(len + 16) };
				int n = 0;
				Check(EVP_EncryptInit_ex(c, nullptr, nullptr, nullptr, nonce) == 1, "nonce");
				Check(EVP_EncryptUpdate(c, nullptr, &n, aad, 5) == 1, "aad");
				Check(EVP_EncryptUpdate(c, out.data() + off, &n, in.data() + off, len) == 1, "update");
				Check(EVP_EncryptFinal_ex(c, out.data() + off + n, &n) == 1, "final");
				Check(EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_AEAD_GET_TAG, 16, tag) == 1, "tag");
			}
		}
		std::size_t Bytes() const override { return in.size(); }
	};

	// One signature per iteration over a 1 KB message (the key is generated at setup; timing does not depend on it)
	struct Sign : Workload
	{
		EVP_PKEY* key;
		bool digest;
		std::vector<unsigned char> msg = std::vector<unsigned char>(1024, 0x42), sig = std::vector<unsigned char>(1024);
		Sign(const char* type, const char* param, bool digest) : digest(digest)
		{
			if (std::strcmp(type, "RSA") == 0) key = EVP_PKEY_Q_keygen(nullptr, nullptr, "RSA", (size_t)2048);
			else if (param) key = EVP_PKEY_Q_keygen(nullptr, nullptr, type, param);
			else key = EVP_PKEY_Q_keygen(nullptr, nullptr, type);
			Check(key != nullptr, "keygen");
		}
		~Sign() override { EVP_PKEY_free(key); }
		void Iterate() override
		{
			EVP_MD_CTX* c = EVP_MD_CTX_new();
			std::size_t len = sig.size();
			Check(EVP_DigestSignInit(c, nullptr, digest ? EVP_sha256() : nullptr, nullptr, key) == 1, "sign init");
			Check(EVP_DigestSign(c, sig.data(), &len, msg.data(), msg.size()) == 1, "sign");
			EVP_MD_CTX_free(c);
		}
		std::size_t Bytes() const override { return 1; }
	};

	struct X25519 : Workload
	{
		EVP_PKEY* a = EVP_PKEY_Q_keygen(nullptr, nullptr, "X25519");
		EVP_PKEY* b = EVP_PKEY_Q_keygen(nullptr, nullptr, "X25519");
		unsigned char secret[32];
		~X25519() override { EVP_PKEY_free(a); EVP_PKEY_free(b); }
		void Iterate() override
		{
			EVP_PKEY_CTX* c = EVP_PKEY_CTX_new(a, nullptr);
			std::size_t len = sizeof secret;
			Check(EVP_PKEY_derive_init(c) == 1 && EVP_PKEY_derive_set_peer(c, b) == 1 && EVP_PKEY_derive(c, secret, &len) == 1, "derive");
			EVP_PKEY_CTX_free(c);
		}
		std::size_t Bytes() const override { return 1; }
	};

	// Decodes a real photo (1024x1030 RGB PNG) into an RGB buffer
	struct PngDecode : Workload
	{
		std::vector<unsigned char> in = ReadInput("photo.png"), out;
		void Iterate() override
		{
			png_image image;
			std::memset(&image, 0, sizeof image);
			image.version = PNG_IMAGE_VERSION;
			if (!png_image_begin_read_from_memory(&image, in.data(), in.size())) throw ElpidaException("png: ", image.message);
			image.format = PNG_FORMAT_RGB;
			out.resize(PNG_IMAGE_SIZE(image));
			if (!png_image_finish_read(&image, nullptr, out.data(), 0, nullptr)) throw ElpidaException("png: ", image.message);
		}
		std::size_t Bytes() const override { return in.size(); }
	};

	static const char* const Names[] = { "SHA-256", "AES-256-CBC", "AES-256-GCM records", "ChaCha20-Poly1305 records",
										 "RSA-2048 sign", "ECDSA P-256 sign", "Ed25519 sign", "X25519 derive", "PNG decode", "SQLite app database", "QuickJS marked+acorn", "Spectrogram", "FLAC decode", "JPEG decode", "Photo filters", "Box2D physics", "Route finding" };

	std::unique_ptr<Workload> MakeBatch2(int kind);
	std::unique_ptr<Workload> MakeBatch3(int kind);

	static std::unique_ptr<Workload> Make(int kind)
	{
		if (kind >= 11) return MakeBatch3(kind);
		if (kind >= 9) return MakeBatch2(kind);
		switch (kind)
		{
		case 0: return std::make_unique<Sha256>();
		case 1: return std::make_unique<CbcEncrypt>();
		case 2: return std::make_unique<AeadRecords>(EVP_aes_256_gcm());
		case 3: return std::make_unique<AeadRecords>(EVP_chacha20_poly1305());
		case 4: return std::make_unique<Sign>("RSA", nullptr, true);
		case 5: return std::make_unique<Sign>("EC", "P-256", true);
		case 6: return std::make_unique<Sign>("ED25519", nullptr, false);
		case 7: return std::make_unique<X25519>();
		default: return std::make_unique<PngDecode>();
		}
	}

	class CandidateTask : public MicroTask
	{
	public:
		explicit CandidateTask(int kind) : _kind(kind) { }
		void Prepare(SharedPtr<AbstractTaskData> inputData) override { _data = std::move(inputData); _w = Make(_kind); }
		SharedPtr<AbstractTaskData> Finalize() override { _w.reset(); return std::move(_data); }
		Size GetProcessedDataSize() const override { return _w->Bytes(); }
	protected:
		void DoRunImpl(const CancellationToken&) override { auto& w = *_w; Exec([&]() { w.Iterate(); }); }
		TaskInfo DoGetInfo() const override
		{
			return { Names[_kind], "Test-only candidate", (_kind >= 4 && _kind <= 7) || _kind == 9 || _kind == 10 || _kind >= 15 ? "ops" : "B", "Rate", ResultType::Throughput };
		}
		Size GetOperationsPerformedPerRun() override { return 1; }
		UniquePtr<Task> DoDuplicate() const override { return std::make_unique<CandidateTask>(_kind); }
	private:
		int _kind;
		SharedPtr<AbstractTaskData> _data;
		std::unique_ptr<Workload> _w;
	};

	class CandidateBenchmark : public Benchmark
	{
	public:
		explicit CandidateBenchmark(int kind) : _kind(kind) { }
		Vector<TaskConfiguration> GetRequiredConfiguration() const override { return {}; }
	protected:
		Vector<UniquePtr<Task>> GetTasks(BenchmarkRunContext& context) const override
		{
			Vector<UniquePtr<Task>> tasks;
			tasks.push_back(CreateTask<CandidateTask>(_kind));
			return tasks;
		}
		void DoGetBenchmarkInfo(String& name, String& description, size_t& index, std::vector<TaskInfo>& infos) const override
		{
			name = Names[_kind];
			description = "Test-only candidate";
			index = 0;
			infos.push_back(CandidateTask(_kind).GetInfo());
		}
	private:
		int _kind;
	};

	std::size_t CandidateCount() { return sizeof Names / sizeof Names[0]; }
	Benchmark* NewCandidate(int kind) { return new CandidateBenchmark(kind); }
}
