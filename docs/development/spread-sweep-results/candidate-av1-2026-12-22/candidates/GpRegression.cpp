// TEST-ONLY candidate (round 4, double precision): Gaussian-process regression, as scikit-learn's
// GaussianProcessRegressor.fit + predict(return_std=True) does it (kernel matrix, Cholesky, triangular solves).
// Index 7: the plain loops below; index 8: the same steps blocked as LAPACK/OpenBLAS run them (CholeskyBlocked, TrsmBlocked).
// Data: positions of OSM road nodes in Cambridge (the Route finding benchmark's asset, ODbL), target = each node's
// number of road segments (from the same file). 256 training nodes and 256 query nodes, taken at fixed strides.
// One iteration: RBF kernel (length 250 m) + noise on the training set, Cholesky in place (right-looking, the
// trailing update as column axpys, like dpotrf's dsyrk/dgemm), alpha = K^-1 y by two triangular solves, then for
// the queries the cross-kernel, mean = K*^T alpha and std from V = L^-1 K* (dtrsm-style, row updates over all
// queries). Column-major arrays.
#include "Workload.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace Elpida::Benchmarks::Candidates4
{
	namespace
	{
		constexpr std::size_t N = 256;	// training points
		constexpr std::size_t M = 256;	// query points

		class GpRegression final : public Workload
		{
		public:
			explicit GpRegression(bool blocked) : _blocked(blocked)
			{
				const auto text = ReadInput("RoadNetwork.txt");
				std::string s(text.begin(), text.end());
				char* end = s.data();
				const auto nodes = static_cast<std::size_t>(std::strtoul(end, &end, 10));
				const auto segments = static_cast<std::size_t>(std::strtoul(end, &end, 10));
				std::vector<double> x(nodes), y(nodes);
				const double metresPerDegree = 111195.0;
				const double lonScale = std::cos(52.2 * 3.14159265358979323846 / 180.0);
				for (std::size_t i = 0; i < nodes; ++i)
				{
					const double lat = static_cast<double>(std::strtol(end, &end, 10)) * 1e-7;
					const double lon = static_cast<double>(std::strtol(end, &end, 10)) * 1e-7;
					y[i] = lat * metresPerDegree;
					x[i] = lon * metresPerDegree * lonScale;
				}
				std::vector<int> degree(nodes, 0);
				for (std::size_t i = 0; i < segments; ++i)
				{
					const auto a = std::strtoul(end, &end, 10);
					const auto b = std::strtoul(end, &end, 10);
					if (a < nodes && b < nodes) { ++degree[a]; ++degree[b]; }
				}
				// Training nodes from the first half of the file, queries from the second half: a compact area keeps
				// the kernel non-trivial (OSM node order follows the ways, so nearby ids are nearby places)
				const std::size_t base = nodes / 4;
				_tx.resize(N); _ty.resize(N); _target.resize(N);
				_qx.resize(M); _qy.resize(M);
				double mean = 0;
				for (std::size_t i = 0; i < N; ++i)
				{
					const std::size_t j = base + i * 7;
					_tx[i] = x[j]; _ty[i] = y[j]; _target[i] = degree[j];
					mean += degree[j];
				}
				mean /= N;
				for (auto& t : _target) t -= mean;
				for (std::size_t i = 0; i < M; ++i)
				{
					const std::size_t j = base + 3 + i * 7;
					_qx[i] = x[j]; _qy[i] = y[j];
				}
				_k.resize(N * N);
				_ks.resize(N * M);
				_alpha.resize(N);
				_mean.resize(M);
				_std.resize(M);

				const long phases = EnvInt("CAND_GP_PHASES", 0);
				if (phases > 0)
				{
					_timing = true;
					for (long i = 0; i < phases; ++i) Iterate();
					_timing = false;
					static const char* names[] = { "kernel", "cholesky", "alpha", "cross-kernel", "mean", "trsm", "variance" };
					for (int i = 0; i < 7; ++i) std::fprintf(stderr, "GP phase %-12s %.4f ms\n", names[i], _phase[i] / phases * 1e3);
				}
				Iterate();
				double m = 0, sd = 0;
				for (std::size_t i = 0; i < M; ++i) { m += _mean[i]; sd += _std[i]; }
				std::fprintf(stderr, "GP: mean of predictions %.17g, mean std %.17g, hash %016llx\n", m / M, sd / M,
						static_cast<unsigned long long>(Hash()));
			}

			void Iterate() override
			{
				const double inv2l2 = 1.0 / (2.0 * Length * Length);
				Mark(0);
		// Kernel matrix, lower triangle (column-major: element (i, j) at j * N + i)
				for (std::size_t j = 0; j < N; ++j)
				{
					double* col = &_k[j * N];
					// the BLAS-style version fills the whole symmetric matrix, as scikit-learn's kernel does
					for (std::size_t i = _blocked ? 0 : j; i < N; ++i)
					{
						const double dx = _tx[i] - _tx[j], dy = _ty[i] - _ty[j];
						col[i] = Signal * std::exp(-(dx * dx + dy * dy) * inv2l2);
					}
					col[j] += Noise;
				}
				Mark(1);
		// Cholesky, right-looking
				if (_blocked) CholeskyBlocked();
				else for (std::size_t k = 0; k < N; ++k)
				{
					double* ck = &_k[k * N];
					const double d = std::sqrt(ck[k]);
					ck[k] = d;
					const double r = 1.0 / d;
					for (std::size_t i = k + 1; i < N; ++i) ck[i] *= r;
					for (std::size_t j = k + 1; j < N; ++j)
					{
						double* cj = &_k[j * N];
						const double l = ck[j];
						for (std::size_t i = j; i < N; ++i) cj[i] -= ck[i] * l;
					}
				}
				Mark(2);
		// alpha = L^-T L^-1 y (column-oriented solves)
				for (std::size_t i = 0; i < N; ++i) _alpha[i] = _target[i];
				for (std::size_t j = 0; j < N; ++j)
				{
					const double* cj = &_k[j * N];
					_alpha[j] /= cj[j];
					const double a = _alpha[j];
					for (std::size_t i = j + 1; i < N; ++i) _alpha[i] -= cj[i] * a;
				}
				for (std::size_t j = N; j-- > 0;)
				{
					const double* cj = &_k[j * N];
					double s = _alpha[j];
					for (std::size_t i = j + 1; i < N; ++i) s -= cj[i] * _alpha[i];
					_alpha[j] = s / cj[j];
				}
				Mark(3);
		// Cross-kernel K* (N x M, row-major by training point so the solve below updates whole rows)
				for (std::size_t i = 0; i < N; ++i)
				{
					double* row = &_ks[i * M];
					for (std::size_t q = 0; q < M; ++q)
					{
						const double dx = _tx[i] - _qx[q], dy = _ty[i] - _qy[q];
						row[q] = Signal * std::exp(-(dx * dx + dy * dy) * inv2l2);
					}
				}
				Mark(4);
		// Mean = K*^T alpha
				for (std::size_t q = 0; q < M; ++q) _mean[q] = 0.0;
				for (std::size_t i = 0; i < N; ++i)
				{
					const double a = _alpha[i];
					const double* row = &_ks[i * M];
					for (std::size_t q = 0; q < M; ++q) _mean[q] += row[q] * a;
				}
				Mark(5);
		// V = L^-1 K*, in place, rows over all queries (dtrsm, left, lower, no transpose)
				if (_blocked) TrsmBlocked();
				else for (std::size_t j = 0; j < N; ++j)
				{
					const double* cj = &_k[j * N];
					double* rj = &_ks[j * M];
					const double r = 1.0 / cj[j];
					for (std::size_t q = 0; q < M; ++q) rj[q] *= r;
					for (std::size_t i = j + 1; i < N; ++i)
					{
						const double l = cj[i];
						double* ri = &_ks[i * M];
						for (std::size_t q = 0; q < M; ++q) ri[q] -= l * rj[q];
					}
				}
				Mark(6);
		// Variance = k(x, x) - sum of squares of V's column
				for (std::size_t q = 0; q < M; ++q) _std[q] = Signal;
				for (std::size_t i = 0; i < N; ++i)
				{
					const double* row = &_ks[i * M];
					for (std::size_t q = 0; q < M; ++q) _std[q] -= row[q] * row[q];
				}
				for (std::size_t q = 0; q < M; ++q) _std[q] = std::sqrt(_std[q] > 0.0 ? _std[q] : 0.0);
				Mark(7);
			}

			std::size_t Amount() const override { return 1; }

			// BLAS-style version (index 8): LAPACK's blocked algorithms with a register-tiled GEMM, as OpenBLAS runs them.
			static constexpr std::size_t NB = 32;

			// C(i, j) -= sum over p of A(i, p) * B(j, p), A(i, p) = a[i + p * lda], B(j, p) = b[j + p * ldb],
			// C(i, j) = c[i * cis + j * cjs]; m and n multiples of 4. 4x4 tile of accumulators in registers.
			static void GemmSub(std::size_t m, std::size_t n, std::size_t k, const double* a, std::size_t lda,
					const double* b, std::size_t ldb, double* c, std::size_t cis, std::size_t cjs)
			{
				for (std::size_t j0 = 0; j0 < n; j0 += 4)
				{
					for (std::size_t i0 = 0; i0 < m; i0 += 4)
					{
						double acc[4][4] = {};	// [j][i]
						const double* ap = a + i0;
						const double* bp = b + j0;
						for (std::size_t p = 0; p < k; ++p, ap += lda, bp += ldb)
						{
							const double va0 = ap[0], va1 = ap[1], va2 = ap[2], va3 = ap[3];
							for (int j = 0; j < 4; ++j)
							{
								const double vb = bp[j];
								acc[j][0] += va0 * vb;
								acc[j][1] += va1 * vb;
								acc[j][2] += va2 * vb;
								acc[j][3] += va3 * vb;
							}
						}
						for (int j = 0; j < 4; ++j)
							for (int i = 0; i < 4; ++i) c[(i0 + i) * cis + (j0 + j) * cjs] -= acc[j][i];
					}
				}
			}

			// dpotrf (lower): per block column, dsyrk + dpotf2 on the diagonal block, dgemm + dtrsm on the panel below
			void CholeskyBlocked()
			{
				double* k = _k.data();
				for (std::size_t j = 0; j < N; j += NB)
				{
					GemmSub(NB, NB, j, k + j, N, k + j, N, k + j + j * N, 1, N);
					for (std::size_t c = j; c < j + NB; ++c)
					{
						double* cc = k + c * N;
						const double d = std::sqrt(cc[c]);
						cc[c] = d;
						const double r = 1.0 / d;
						for (std::size_t i = c + 1; i < j + NB; ++i) cc[i] *= r;
						for (std::size_t q = c + 1; q < j + NB; ++q)
						{
							double* cq = k + q * N;
							const double l = cc[q];
							for (std::size_t i = q; i < j + NB; ++i) cq[i] -= cc[i] * l;
						}
					}
					const std::size_t below = j + NB;
					if (below >= N) break;
					GemmSub(N - below, NB, j, k + below, N, k + j, N, k + below + j * N, 1, N);
					// panel = panel * L(diagonal block)^-T
					for (std::size_t c = j; c < j + NB; ++c)
					{
						double* cc = k + c * N;
						for (std::size_t p = j; p < c; ++p)
						{
							const double l = k[c + p * N];
							const double* cp = k + p * N;
							for (std::size_t i = below; i < N; ++i) cc[i] -= l * cp[i];
						}
						const double r = 1.0 / k[c + c * N];
						for (std::size_t i = below; i < N; ++i) cc[i] *= r;
					}
				}
			}

			// dtrsm (left, lower, no transpose) on K* (rows of M queries): solve the diagonal block, dgemm below
			void TrsmBlocked()
			{
				const double* l = _k.data();
				double* v = _ks.data();
				for (std::size_t j = 0; j < N; j += NB)
				{
					for (std::size_t r = j; r < j + NB; ++r)
					{
						double* rr = v + r * M;
						for (std::size_t p = j; p < r; ++p)
						{
							const double f = l[r + p * N];
							const double* rp = v + p * M;
							for (std::size_t q = 0; q < M; ++q) rr[q] -= f * rp[q];
						}
						const double inv = 1.0 / l[r + r * N];
						for (std::size_t q = 0; q < M; ++q) rr[q] *= inv;
					}
					const std::size_t below = j + NB;
					if (below >= N) break;
					GemmSub(N - below, M, NB, l + below + j * N, N, v + j * M, M, v + below * M, M, 1);
				}
			}

			// CAND_GP_PHASES=n: time n iterations per phase (debug only; Mark is a no-op otherwise)
			void Mark(int phase)
			{
				if (!_timing) return;
				const auto now = std::chrono::steady_clock::now();
				if (phase > 0) _phase[phase - 1] += std::chrono::duration<double>(now - _last).count();
				_last = now;
			}
			bool _timing = false;
			double _phase[7]{};
			std::chrono::steady_clock::time_point _last;

		private:
			static constexpr double Length = 250.0;
			static constexpr double Signal = 1.0;
			static constexpr double Noise = 0.1;

			std::uint64_t Hash() const
			{
				std::uint64_t h = 1469598103934665603ull;
				auto mix = [&](const std::vector<double>& v)
				{
					for (double d : v)
					{
						std::uint64_t b;
						std::memcpy(&b, &d, sizeof b);
						h = (h ^ b) * 1099511628211ull;
					}
				};
				mix(_mean);
				mix(_std);
				return h;
			}

			bool _blocked;
			std::vector<double> _tx, _ty, _target, _qx, _qy;
			std::vector<double> _k, _ks, _alpha, _mean, _std;
		};
	}

	std::unique_ptr<Workload> MakeGpRegression() { return std::make_unique<GpRegression>(false); }
	std::unique_ptr<Workload> MakeGpRegressionBlas() { return std::make_unique<GpRegression>(true); }
}
