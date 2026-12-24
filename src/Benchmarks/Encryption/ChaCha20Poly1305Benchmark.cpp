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

#include "ChaCha20Poly1305Benchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "InflateTask.hpp"
#include "ChaCha20Poly1305RecordsTask.hpp"

namespace Elpida::Benchmarks::Encryption
{
	// A tar of real files (a book, bills and Wikidata items) compressed with zlib: the input of the Zlib
	// decompression benchmark, embedded at build time from src/Benchmarks/Compression/Assets
	extern const unsigned char ArchiveInput[];
	extern const std::size_t ArchiveInput_SIZE;


	Vector<TaskConfiguration> ChaCha20Poly1305Benchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> ChaCha20Poly1305Benchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(ArchiveInput, ArchiveInput_SIZE));
		tasks.push_back(CreateTask<InflateTask>());
		tasks.push_back(CreateTask<ChaCha20Poly1305RecordsTask>());
		return tasks;
	}

	void ChaCha20Poly1305Benchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "ChaCha20-Poly1305";
		description = "Encrypts real files (a book, bills and Wikidata items, 1.25 MB) with ChaCha20-Poly1305 in TLS 1.3 records, as TLS does on processors without AES instructions";
		taskToUseAsScoreIndex = 2;

		taskInfos.push_back(EmbeddedDocumentTask(ArchiveInput, ArchiveInput_SIZE).GetInfo());
		taskInfos.push_back(InflateTask().GetInfo());
		taskInfos.push_back(ChaCha20Poly1305RecordsTask().GetInfo());
	}
} // Elpida::Benchmarks::Encryption
