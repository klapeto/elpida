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

#include "SpectrogramBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "SpectrogramTask.hpp"

namespace Elpida::Benchmarks::Math
{
	// 10 s of the overture of Le nozze di Figaro (Musopen, public domain) as 16-bit mono PCM, embedded at build time
	// from Assets/
	extern const unsigned char SpectrogramInput[];
	extern const std::size_t SpectrogramInput_SIZE;


	Vector<TaskConfiguration> SpectrogramBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> SpectrogramBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(SpectrogramInput, SpectrogramInput_SIZE));
		tasks.push_back(CreateTask<SpectrogramTask>());
		return tasks;
	}

	void SpectrogramBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Spectrogram";
		description = "Computes the spectrogram of 10 seconds of a real recording (Mozart, mono, 44.1 kHz), all threads sharing its chunks of frames";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentTask(SpectrogramInput, SpectrogramInput_SIZE).GetInfo());
		taskInfos.push_back(SpectrogramTask().GetInfo());
	}
} // Elpida::Benchmarks::Math
