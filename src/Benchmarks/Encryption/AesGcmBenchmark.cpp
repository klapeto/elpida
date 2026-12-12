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

#include "AesGcmBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "InflateTask.hpp"
#include "AesGcmRecordsTask.hpp"

namespace Elpida::Benchmarks::Encryption
{
	// A tar of real files (a book, bills and Wikidata items) compressed with zlib: the input of the Zlib
	// decompression benchmark, embedded at build time from src/Benchmarks/Compression/Assets
	extern const unsigned char ArchiveInput[];
	extern const std::size_t ArchiveInput_SIZE;


	Vector<TaskConfiguration> AesGcmBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> AesGcmBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(ArchiveInput, ArchiveInput_SIZE));
		tasks.push_back(CreateTask<InflateTask>());
		tasks.push_back(CreateTask<AesGcmRecordsTask>());
		return tasks;
	}

	void AesGcmBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "AES-256-GCM";
		description = "Encrypts real files (a book, bills and Wikidata items, 1.25 MB) with AES-256-GCM in TLS 1.3 records";
		taskToUseAsScoreIndex = 2;

		taskInfos.push_back(EmbeddedDocumentTask(ArchiveInput, ArchiveInput_SIZE).GetInfo());
		taskInfos.push_back(InflateTask().GetInfo());
		taskInfos.push_back(AesGcmRecordsTask().GetInfo());
	}
} // Elpida::Benchmarks::Encryption
