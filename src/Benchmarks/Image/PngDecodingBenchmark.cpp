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

#include "PngDecodingBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "DecodePngTask.hpp"

namespace Elpida::Benchmarks::Image
{
	// A photo (Buzz Aldrin on the Moon, NASA AS11-40-5903, public domain), embedded at build time from Assets/
	extern const unsigned char PhotoPng[];
	extern const std::size_t PhotoPng_SIZE;


	Vector<TaskConfiguration> PngDecodingBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> PngDecodingBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(PhotoPng, PhotoPng_SIZE));
		tasks.push_back(CreateTask<DecodePngTask>());
		return tasks;
	}

	void PngDecodingBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "PNG decoding";
		description = "Decodes a photo (1024x1030 PNG, 1.3 MB) to RGB pixels with libpng";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentTask(PhotoPng, PhotoPng_SIZE).GetInfo());
		taskInfos.push_back(DecodePngTask().GetInfo());
	}
} // Elpida::Benchmarks::Image
