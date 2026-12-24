// TEST-ONLY candidate benchmarks, round 4 (out/claude/src-cand4, never in the repository).
#include "Elpida/Core/BenchmarkGroup.hpp"
#include "Elpida/Core/Vector.hpp"
#include "Elpida/Core/UniquePtr.hpp"
#include "Elpida/Core/ModuleExports.hpp"

namespace Elpida::Benchmarks::Candidates4
{
	std::size_t CandidateCount();
	Benchmark* NewCandidate(int kind);
}
using namespace Elpida;
using namespace Elpida::Benchmarks::Candidates4;

ELPIDA_CREATE_BENCHMARK_GROUP_FUNC()
{
	Vector<UniquePtr<Benchmark>> vec;
	for (std::size_t i = 0; i < CandidateCount(); ++i) vec.emplace_back(NewCandidate((int)i));
	return new BenchmarkGroup("Candidate benchmarks 4", std::move(vec));
}

ELPIDA_DESTROY_BENCHMARK_GROUP_FUNC(BenchmarkGroup* ptr)
{
	delete ptr;
}
