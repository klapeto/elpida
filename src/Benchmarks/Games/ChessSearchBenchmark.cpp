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

#include "ChessSearchBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "ChessSearchTask.hpp"

namespace Elpida::Benchmarks::Games
{
	Vector<TaskConfiguration> ChessSearchBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> ChessSearchBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<ChessSearchTask>());
		return tasks;
	}

	void ChessSearchBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Chess search";
		description = "Searches positions from real games to a fixed depth with the Stockfish 11 chess engine";
		taskToUseAsScoreIndex = 0;

		taskInfos.push_back(ChessSearchTask().GetInfo());
	}
} // Elpida::Benchmarks::Games
