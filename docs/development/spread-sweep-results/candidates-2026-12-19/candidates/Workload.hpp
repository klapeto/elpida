// TEST-ONLY candidate benchmarks, round 3: one Workload per candidate; inputs read from $ELPIDA_CAND_DIR at Prepare.
#pragma once

#include "Elpida/Core/ElpidaException.hpp"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace Elpida::Benchmarks::Candidates3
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

	std::unique_ptr<Workload> MakeSparseSolver();	// SparseSolver.cpp
	std::unique_ptr<Workload> MakeSatSolver();	// SatSolver.cpp
}
