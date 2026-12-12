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

#include "FlacDecodingBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "DecodeFlacTask.hpp"

namespace Elpida::Benchmarks::Audio
{
	// 10 s of the overture of Le nozze di Figaro (Musopen, public domain) as FLAC, embedded at build time from Assets/
	extern const unsigned char FlacDecodingInput[];
	extern const std::size_t FlacDecodingInput_SIZE;


	Vector<TaskConfiguration> FlacDecodingBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> FlacDecodingBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(FlacDecodingInput, FlacDecodingInput_SIZE));
		tasks.push_back(CreateTask<DecodeFlacTask>());
		return tasks;
	}

	void FlacDecodingBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "FLAC decoding";
		description = "Decodes 10 seconds of a real recording (Mozart, stereo, 44.1 kHz, 901 KB of FLAC) with dr_flac";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentTask(FlacDecodingInput, FlacDecodingInput_SIZE).GetInfo());
		taskInfos.push_back(DecodeFlacTask().GetInfo());
	}
} // Elpida::Benchmarks::Audio
