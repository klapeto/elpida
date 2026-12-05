// CalculateInverseDirect existed only for this test: build against the Matrix.hpp of commit 6265cb40
// (git show 6265cb40:include/Elpida/Math/Matrix.hpp), see docs/development/run-to-run-spread.md ("Reproducing").
// How many ulps CalculateInverseClosedForm differs from CalculateInverse: on the benchmark matrix and on random ones.
// clang++ -std=c++17 -O2 -ffp-contract=off -march=x86-64 -Iinclude scripts/parity/matrix-inverse/ulp-differences.cpp
#include "Elpida/Math/Matrix.hpp"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <random>
using M = Elpida::Math::Matrix<float, 4, 4>;
static long Ulp(float a, float b) { int32_t x, y; std::memcpy(&x, &a, 4); std::memcpy(&y, &b, 4); if (x < 0) x = INT32_MIN - x; if (y < 0) y = INT32_MIN - y; return std::labs((long)x - y); }
int main()
{
	M m{ -0.707, 0.0, -0.707, -13.8, 0.5, 0.94, 7.0, 8.0, 9.0, -10.0, -1.0, 1.0, 945.13, 51.0, 12.1, 121.4 };
	M a = m.CalculateInverse(), b = m.CalculateInverseDirect(), c = m.CalculateInverseClosedForm();
	int diffA = 0, diffC = 0; long maxC = 0;
	for (int i = 0; i < 16; ++i) { diffA += Ulp(a[i], b[i]) != 0; long u = Ulp(a[i], c[i]); diffC += u != 0; if (u > maxC) maxC = u; }
	printf("benchmark matrix: direct differs in %d/16 elements; closed form differs in %d/16, at most %ld ulp\n", diffA, diffC, maxC);
	std::mt19937 rng(1); std::uniform_real_distribution<float> d(-100.0f, 100.0f);
	long hist[5] = {}; long n = 0;
	for (int k = 0; k < 1000000; ++k)
	{
		M r{ d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng) };
		if (r.CalculateDeterminant() < 1e-8) continue;
		M x = r.CalculateInverse(), y = r.CalculateInverseClosedForm();
		for (int i = 0; i < 16; ++i) { long u = Ulp(x[i], y[i]); hist[u == 0 ? 0 : u <= 2 ? 1 : u <= 16 ? 2 : u <= 1024 ? 3 : 4]++; ++n; }
	}
	printf("random (det > 0), %ld elements: identical %.1f%%, 1-2 ulp %.1f%%, 3-16 ulp %.1f%%, 17-1024 ulp %.2f%%, more %.3f%%\n", n,
		100.0*hist[0]/n, 100.0*hist[1]/n, 100.0*hist[2]/n, 100.0*hist[3]/n, 100.0*hist[4]/n);
}
