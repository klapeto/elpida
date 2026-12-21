// TEST-ONLY candidate: SAT solving with MiniSat 2.2 (its simplifying solver, as the minisat program runs by default).
// The instance is a hardware verification problem from the SAT Competition 2006 (manol-pipe-c7b_i, Manolios:
// pipelined machine correctness, unsatisfiable; 26173 variables, 77473 clauses). One Iterate: a new solver, the
// clauses added, variable elimination, then search up to 40000 conflicts (past the first reduction of
// the learnt clauses), so the work is the same on every
// machine. The counts of the first Iterate are printed as a check.
#include "Workload.hpp"

#include "minisat/simp/SimpSolver.h"

#include <cstring>

namespace Elpida::Benchmarks::Candidates3
{
	namespace
	{
		class SatSolver final : public Workload
		{
		public:
			SatSolver()
			{
				const auto text = ReadInput("manol-pipe-c7b_i.cnf");
				const char* s = reinterpret_cast<const char*>(text.data());
				const char* end = s + text.size();
				while (s < end)
				{
					if (*s == 'c' || *s == 'p')
					{
						if (*s == 'p') std::sscanf(s, "p cnf %d %d", &_variables, &_clauses);
						while (s < end && *s != '\n') ++s;
						++s;
						continue;
					}
					if (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') { ++s; continue; }
					char* next;
					const long v = std::strtol(s, &next, 10);
					if (next == s) throw ElpidaException("manol-pipe-c7b_i.cnf: parse error");
					_literals.push_back(static_cast<int>(v));
					s = next;
				}
				_budget = EnvInt("CAND_SAT_CONFLICTS", 40000);
			}

			void Iterate() override
			{
				Minisat::SimpSolver solver;
				solver.verbosity = 0;
				for (int v = 0; v < _variables; ++v) solver.newVar();
				Minisat::vec<Minisat::Lit> clause;
				for (int lit: _literals)
				{
					if (lit == 0)
					{
						solver.addClause_(clause);
						clause.clear();
						continue;
					}
					const int var = (lit > 0 ? lit : -lit) - 1;
					clause.push(Minisat::mkLit(var, lit < 0));
				}
				solver.setConfBudget(_budget);
				Minisat::vec<Minisat::Lit> assumptions;
				const Minisat::lbool result = solver.solveLimited(assumptions);
				if (!_reported)
				{
					_reported = true;
					std::fprintf(stderr, "sat: vars %d clauses %d budget %ld result %s conflicts %llu decisions %llu "
										 "propagations %llu learnts %d\n", _variables, _clauses, _budget,
							result == Minisat::l_True ? "sat" : result == Minisat::l_False ? "unsat" : "undef",
							(unsigned long long)solver.conflicts, (unsigned long long)solver.decisions,
							(unsigned long long)solver.propagations, solver.nLearnts());
				}
			}

			std::size_t Amount() const override { return 1; }

		private:
			std::vector<int> _literals;
			int _variables = 0;
			int _clauses = 0;
			long _budget = 0;
			bool _reported = false;
		};
	}

	std::unique_ptr<Workload> MakeSatSolver() { return std::make_unique<SatSolver>(); }
}
