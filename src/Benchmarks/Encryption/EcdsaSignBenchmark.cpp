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

#include "EcdsaSignBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EcdsaSignTask.hpp"

namespace Elpida::Benchmarks::Encryption
{
	Vector<TaskConfiguration> EcdsaSignBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> EcdsaSignBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EcdsaSignTask>());
		return tasks;
	}

	void EcdsaSignBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "ECDSA P-256 signing";
		description = "Signs TLS 1.3 handshake messages with ECDSA over P-256, as a web server does";
		taskToUseAsScoreIndex = 0;

		taskInfos.push_back(EcdsaSignTask().GetInfo());
	}
} // Elpida::Benchmarks::Encryption
