/*
 *  Copyright (c) 2026  Ioannis Panagiotopoulos
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "ChessSearchTask.hpp"

#include "Elpida/Core/ElpidaException.hpp"

#include "bitboard.h"
#include "endgame.h"
#include "movegen.h"
#include "position.h"
#include "search.h"
#include "thread.h"
#include "uci.h"
#include "syzygy/tbprobe.h"

#include <atomic>
#include <deque>
#include <iostream>
#include <sstream>
#include <streambuf>

namespace PSQT
{
	void init();
}

// Stockfish's benchmark.cpp: the commands of its "bench" (its positions from real games)
std::vector<std::string> setup_bench(const Position&, std::istream&);

namespace Elpida::Benchmarks::Games
{
	// Search depth, hash table size (MB) and the nodes the 42 positions take to that depth: the same on every target,
	// so a different count means the engine did different work
	static constexpr int Depth = 10;
	static constexpr const char* HashMegabytes = "4";
	static constexpr std::uint64_t ExpectedNodes = 1208996;

	// Stockfish keeps its engine state in globals, so one search at a time per process
	static std::atomic<int> ActiveTasks{ 0 };

	// Stockfish writes its search information and best move to std::cout; it is discarded while the task runs
	class NullBuffer final : public std::streambuf
	{
	protected:
		int overflow(int c) override { return c; }
	};

	class CoutRedirect final
	{
	public:
		explicit CoutRedirect(std::streambuf* buffer) : _old(std::cout.rdbuf(buffer)) { }
		~CoutRedirect() { std::cout.rdbuf(_old); }
		CoutRedirect(const CoutRedirect&) = delete;
		CoutRedirect& operator=(const CoutRedirect&) = delete;
	private:
		std::streambuf* _old;
	};

	static void InitializeStockfish()
	{
		static bool initialized = false;
		if (initialized) return;
		UCI::init(Options);
		PSQT::init();
		Bitboards::init();
		Position::init();
		Bitbases::init();
		Endgames::init();
		// One search thread object (the main thread of its pool). Stockfish starts it, but the searches below run
		// on the calling thread, so the measured (pinned) thread does the work on every OS. The hash table is
		// resized only once the pool exists (the resize waits for the main thread).
		Threads.set(1);
		Options["Hash"] = std::string(HashMegabytes);
		initialized = true;
	}

	// Stockfish's ThreadPool::start_thinking() without its last step: the search runs here instead of on the pool's
	// thread. states must stay alive during the search.
	static std::uint64_t RunSearch(Position& position, StateListPtr& states)
	{
		MainThread* main = Threads.main();
		main->stopOnPonderhit = Threads.stop = false;
		Threads.increaseDepth = true;
		main->ponder = false;

		Search::LimitsType limits;
		limits.depth = Depth;
		limits.startTime = now();
		Search::Limits = limits;

		Search::RootMoves rootMoves;
		for (const auto& move : MoveList<LEGAL>(position))
		{
			rootMoves.emplace_back(move);
		}
		if (!rootMoves.empty())
		{
			Tablebases::rank_root_moves(position, rootMoves);
		}

		const StateInfo backup = states->back();
		main->nodes = main->tbHits = main->nmpMinPly = 0;
		main->rootDepth = main->completedDepth = 0;
		main->rootMoves = rootMoves;
		main->rootPos.set(position.fen(), position.is_chess960(), &states->back(), main);
		states->back() = backup;

		main->search();
		return Threads.nodes_searched();
	}

	ChessSearchTask::~ChessSearchTask()
	{
		if (_active) --ActiveTasks;
	}

	void ChessSearchTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		if (!_active)
		{
			if (++ActiveTasks > 1)
			{
				--ActiveTasks;
				throw ElpidaException("Chess search runs on one thread only");
			}
			_active = true;
		}

		NullBuffer null;
		CoutRedirect redirect(&null);
		InitializeStockfish();

		// The positions of Stockfish's bench, without the Chess960 ones
		Position start;
		StateInfo startState;
		start.set("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", false, &startState, Threads.main());
		std::istringstream arguments("16 1 1 default depth");
		bool chess960 = false;
		_positions.clear();
		for (const auto& command : setup_bench(start, arguments))
		{
			if (command.find("UCI_Chess960 value true") != std::string::npos) chess960 = true;
			if (command.find("UCI_Chess960 value false") != std::string::npos) chess960 = false;
			if (!chess960 && command.rfind("position fen ", 0) == 0) _positions.push_back(command.substr(13));
		}
	}

	SharedPtr<AbstractTaskData> ChessSearchTask::Finalize()
	{
		if (_active)
		{
			--ActiveTasks;
			_active = false;
		}
		return std::move(_input);
	}

	Size ChessSearchTask::GetProcessedDataSize() const
	{
		return _positions.size();
	}

	void ChessSearchTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		NullBuffer null;
		CoutRedirect redirect(&null);
		Exec([&]()
		{
			// Each pass starts from a cleared hash table and cleared histories
			Search::clear();
			std::uint64_t nodes = 0;
			for (const auto& line : _positions)
			{
				std::istringstream stream(line);
				std::string fen, token;
				while (stream >> token && token != "moves") fen += token + " ";

				StateListPtr states(new std::deque<StateInfo>(1));
				Position position;
				position.set(fen, false, &states->back(), Threads.main());
				while (stream >> token)
				{
					const Move move = UCI::to_move(position, token);
					if (move == MOVE_NONE) break;
					states->emplace_back();
					position.do_move(move, states->back());
				}
				nodes += RunSearch(position, states);
			}
			if (nodes != ExpectedNodes)
			{
				throw ElpidaException("Chess search: ", nodes, " nodes searched, expected ", ExpectedNodes);
			}
		});
	}

	TaskInfo ChessSearchTask::DoGetInfo() const
	{
		return {
				"Chess search",
				"Searches chess positions to a fixed depth with Stockfish 11",
				"positions",
				"The rate of searching positions",
				ResultType::Throughput
		};
	}

	Size ChessSearchTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> ChessSearchTask::DoDuplicate() const
	{
		return std::make_unique<ChessSearchTask>();
	}
} // Elpida::Benchmarks::Games
