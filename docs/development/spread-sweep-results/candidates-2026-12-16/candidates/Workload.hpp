// TEST-ONLY candidate benchmarks, round 2: one Workload per candidate; inputs read from $ELPIDA_CAND_DIR at Prepare.
#pragma once

#include "Elpida/Core/ElpidaException.hpp"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace Elpida::Benchmarks::Candidates2
{
	struct Workload
	{
		virtual ~Workload() = default;
		virtual void Iterate() = 0;
		// Bytes (or operations) processed by one Iterate()
		virtual std::size_t Amount() const = 0;
	};

	inline std::string InputPath(const std::string& name)
	{
		const char* dir = std::getenv("ELPIDA_CAND_DIR");
		return std::string(dir ? dir : ".") + "/" + name;
	}

	inline std::vector<unsigned char> ReadInput(const std::string& name)
	{
		const std::string path = InputPath(name);
		FILE* f = std::fopen(path.c_str(), "rb");
		if (!f) throw ElpidaException("cannot open ", path);
		std::vector<unsigned char> data;
		unsigned char buf[65536];
		std::size_t n;
		while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.insert(data.end(), buf, buf + n);
		std::fclose(f);
		return data;
	}

	inline long EnvInt(const char* name, long fallback)
	{
		const char* v = std::getenv(name);
		return v ? std::strtol(v, nullptr, 10) : fallback;
	}

	// BatchA.cpp
	std::unique_ptr<Workload> MakeZstdDecompress();
	std::unique_ptr<Workload> MakeXzDecompress();
	std::unique_ptr<Workload> MakeChessSearch();
	std::unique_ptr<Workload> MakeTextShaping();

	// BatchB.cpp
	std::unique_ptr<Workload> MakeH264Decode();
	std::unique_ptr<Workload> MakeX264Encode();
	std::unique_ptr<Workload> MakeX264EncodeMT();
	std::unique_ptr<Workload> MakeOpusEncode();
	std::unique_ptr<Workload> MakeWebpEncode();

	// BatchC.cpp
	std::unique_ptr<Workload> MakeImageClassification();
	std::unique_ptr<Workload> MakeImageClassification160();
	std::unique_ptr<Workload> MakeImageClassification112();

	// BatchD.cpp
	std::unique_ptr<Workload> MakeImageClassificationRt224();
	std::unique_ptr<Workload> MakeImageClassificationRt160();
	std::unique_ptr<Workload> MakeImageClassificationRt112();
}
