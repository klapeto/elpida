// TEST-ONLY candidate: sparse linear solver in double precision. The stiffness matrix of a real structure (Harwell-
// Boeing BCSSTK14, the roof of the Omni Coliseum, Atlanta: 1806 unknowns, 63454 non-zeros as full CSR) solved with
// Jacobi-preconditioned conjugate gradients, as FEM codes do. One Iterate: a solve from x = 0 for a fixed number of
// iterations (b = A * ones), so the work is the same on every machine.
#include "Workload.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

namespace Elpida::Benchmarks::Candidates3
{
	namespace
	{
		class SparseSolver final : public Workload
		{
		public:
			SparseSolver()
			{
				const auto text = ReadInput("bcsstk14.mtx");
				std::istringstream in(std::string(text.begin(), text.end()));
				std::string line;
				std::getline(in, line);
				if (line.find("coordinate real symmetric") == std::string::npos)
					throw ElpidaException("bcsstk14.mtx: not a real symmetric coordinate matrix");
				while (std::getline(in, line) && !line.empty() && line[0] == '%') { }
				std::size_t rows, cols, entries;
				std::istringstream(line) >> rows >> cols >> entries;
				_n = rows;
				std::vector<std::vector<std::pair<int, double>>> byRow(_n);
				for (std::size_t e = 0; e < entries; ++e)
				{
					std::size_t i, j;
					double v;
					in >> i >> j >> v;
					--i; --j;
					byRow[i].emplace_back(static_cast<int>(j), v);
					if (i != j) byRow[j].emplace_back(static_cast<int>(i), v);
				}
				_rowStart.push_back(0);
				_diagonalInverse.resize(_n);
				for (std::size_t i = 0; i < _n; ++i)
				{
					auto& r = byRow[i];
					std::sort(r.begin(), r.end());
					for (auto& [j, v]: r)
					{
						_column.push_back(j);
						_value.push_back(v);
						if (static_cast<std::size_t>(j) == i) _diagonalInverse[i] = 1.0 / v;
					}
					_rowStart.push_back(static_cast<int>(_column.size()));
				}
				_b.assign(_n, 0.0);
				std::vector<double> ones(_n, 1.0);
				Multiply(ones.data(), _b.data());
				_x.resize(_n); _r.resize(_n); _z.resize(_n); _p.resize(_n); _q.resize(_n);
				_iterations = static_cast<std::size_t>(EnvInt("CAND_CG_ITERATIONS", 100));
			}

			void Iterate() override
			{
				const std::size_t n = _n;
				double* x = _x.data(); double* r = _r.data(); double* z = _z.data();
				double* p = _p.data(); double* q = _q.data();
				const double* d = _diagonalInverse.data();
				double rz = 0;
				for (std::size_t i = 0; i < n; ++i)
				{
					x[i] = 0;
					r[i] = _b[i];
					z[i] = d[i] * r[i];
					p[i] = z[i];
					rz += r[i] * z[i];
				}
				for (std::size_t k = 0; k < _iterations; ++k)
				{
					Multiply(p, q);
					double pq = 0;
					for (std::size_t i = 0; i < n; ++i) pq += p[i] * q[i];
					const double alpha = rz / pq;
					double rzNew = 0;
					for (std::size_t i = 0; i < n; ++i)
					{
						x[i] += alpha * p[i];
						r[i] -= alpha * q[i];
						z[i] = d[i] * r[i];
						rzNew += r[i] * z[i];
					}
					const double beta = rzNew / rz;
					rz = rzNew;
					for (std::size_t i = 0; i < n; ++i) p[i] = z[i] + beta * p[i];
				}
				if (!_reported)
				{
					_reported = true;
					double rr = 0, bb = 0, err = 0;
					for (std::size_t i = 0; i < n; ++i)
					{
						rr += r[i] * r[i];
						bb += _b[i] * _b[i];
						err = std::max(err, std::fabs(x[i] - 1.0));
					}
					std::fprintf(stderr, "sparse: n %zu nnz %zu iterations %zu |r|/|b| %.17g max|x-1| %.17g\n", n,
							_value.size(), _iterations, std::sqrt(rr / bb), err);
				}
			}

			std::size_t Amount() const override { return _iterations; }

		private:
			void Multiply(const double* in, double* out) const
			{
				const int* start = _rowStart.data();
				const int* column = _column.data();
				const double* value = _value.data();
				for (std::size_t i = 0; i < _n; ++i)
				{
					double sum = 0;
					for (int k = start[i]; k < start[i + 1]; ++k) sum += value[k] * in[column[k]];
					out[i] = sum;
				}
			}

			std::size_t _n = 0;
			std::size_t _iterations = 0;
			std::vector<int> _rowStart;
			std::vector<int> _column;
			std::vector<double> _value;
			std::vector<double> _diagonalInverse;
			std::vector<double> _b, _x, _r, _z, _p, _q;
			bool _reported = false;
		};
	}

	std::unique_ptr<Workload> MakeSparseSolver() { return std::make_unique<SparseSolver>(); }
}
