// Check of ParallelNBodySystem's synchronisation, independent of the reasoning in its comments: S steps with 1 thread
// and with T threads (each thread advancing chunks until S * chunks tickets are used), under ThreadSanitizer; the
// final positions must be bit-identical (every body's sum runs in the same order whatever thread computes it).
// Build: see tsan-check.sh
#define private public
#include "ParallelNBodySystem.hpp"
#undef private
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#include "Elpida/Core/ElpidaException.hpp"
// the library's definition, so the harness needs only ParallelNBodySystem.cpp
Elpida::ElpidaException::ElpidaException(const String& arg) : std::runtime_error(arg) {}
using Elpida::Benchmarks::Math::ParallelNBodySystem;
static std::vector<double> Run(std::size_t threads, std::size_t steps, std::size_t n, std::size_t chunk)
{
	ParallelNBodySystem system(n, chunk);
	const std::size_t total = steps * (n / chunk);
	std::atomic<std::size_t> calls{ 0 };
	std::vector<std::thread> pool;
	for (std::size_t t = 0; t < threads; ++t)
		pool.emplace_back([&]() { while (calls.fetch_add(1) < total) system.AdvanceNextChunk(); });
	for (auto& th : pool) th.join();
	std::vector<double> out;
	for (int axis = 0; axis < 3; ++axis)
		for (double v : system._positions[steps & 1][axis]) out.push_back(v);
	return out;
}
int main(int argc, char** argv)
{
	std::size_t threads = argc > 1 ? std::atoi(argv[1]) : 20, steps = argc > 2 ? std::atoi(argv[2]) : 20;
	auto a = Run(1, steps, 512, 16);
	int bad = 0;
	for (int rep = 0; rep < 5; ++rep)
	{
		auto b = Run(threads, steps, 512, 16);
		if (std::memcmp(a.data(), b.data(), a.size() * sizeof(double)) != 0) ++bad;
	}
	std::printf("threads %zu steps %zu: %d of 5 differ from 1 thread; sample x0 %.17g\n", threads, steps, bad, a[0]);
	return bad != 0;
}
