// CalculateInverseDirect existed only for this test: build against the Matrix.hpp of commit 6265cb40
// (git show 6265cb40:include/Elpida/Math/Matrix.hpp), see docs/development/run-to-run-spread.md ("Reproducing").
// Checks the three 4x4 inverses of Elpida::Math::Matrix: CalculateInverseDirect must be bit-identical to
// CalculateInverse; for CalculateInverseClosedForm, the largest relative difference and the residual |M * inverse - I|.
// clang++ -std=c++17 -O2 -ffp-contract=off -march=x86-64 -Iinclude scripts/parity/matrix-inverse/check-inverses.cpp
#include "Elpida/Math/Matrix.hpp"
#include <cstdio>
#include <cstring>
#include <random>
#include <cmath>
using M = Elpida::Math::Matrix<float, 4, 4>;
int main()
{
	std::mt19937 rng(1);
	std::uniform_real_distribution<float> d(-100.0f, 100.0f);
	long same = 0, total = 0; double maxRelB = 0, maxResid = 0, maxResidOrig = 0;
	for (int n = 0; n < 1000000; ++n)
	{
		M m = n == 0 ? M{ -0.707, 0.0, -0.707, -13.8, 0.5, 0.94, 7.0, 8.0, 9.0, -10.0, -1.0, 1.0, 945.13, 51.0, 12.1, 121.4 }
		             : M{ d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng), d(rng) };
		M a = m.CalculateInverse(), b = m.CalculateInverseDirect(), c = m.CalculateInverseClosedForm();
		++total;
		if (std::memcmp(&a, &b, sizeof(M)) == 0) ++same; else if (same + 5 > total) printf("differs at %d\n", n);
		if (m.CalculateDeterminant() < 1e-8) continue;
		for (int i = 0; i < 16; ++i)
		{
			double rel = std::fabs((double)c[i] - a[i]) / (std::fabs((double)a[i]) + 1e-30);
			if (rel > maxRelB && std::fabs(a[i]) > 1e-6) maxRelB = rel;
		}
		// residual |m*inv - I| (in double) for original and closed form
		for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j)
		{
			double sa = 0, sc = 0;
			for (int k = 0; k < 4; ++k) { sa += (double)m[i*4+k] * a[k*4+j]; sc += (double)m[i*4+k] * c[k*4+j]; }
			double e = i == j ? 1.0 : 0.0;
			maxResidOrig = std::fmax(maxResidOrig, std::fabs(sa - e)); maxResid = std::fmax(maxResid, std::fabs(sc - e));
		}
		if (n == 0) { for (int i = 0; i < 16; ++i) printf("%.9g/%.9g ", a[i], c[i]); printf("\n"); }
	}
	printf("direct bit-identical: %ld / %ld\n", same, total);
	printf("closed form vs original: max rel diff %.3g; max residual |M*inv-I|: original %.3g, closed form %.3g\n", maxRelB, maxResidOrig, maxResid);
}
