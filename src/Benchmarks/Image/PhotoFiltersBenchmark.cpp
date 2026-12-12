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

#include "PhotoFiltersBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "PngDecodingTask.hpp"
#include "PhotoFiltersTask.hpp"

namespace Elpida::Benchmarks::Image
{
	// A photo (Buzz Aldrin on the Moon, NASA AS11-40-5903, public domain), embedded at build time from Assets/
	extern const unsigned char PhotoPng[];
	extern const std::size_t PhotoPng_SIZE;


	Vector<TaskConfiguration> PhotoFiltersBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> PhotoFiltersBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(PhotoPng, PhotoPng_SIZE));
		tasks.push_back(CreateTask<PngDecodingTask>());
		tasks.push_back(CreateTask<PhotoFiltersTask>());
		return tasks;
	}

	void PhotoFiltersBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Photo filters";
		description = "Blurs, sharpens and downscales a photo (1024x1030 RGBA), as a photo editor does";
		taskToUseAsScoreIndex = 2;

		taskInfos.push_back(EmbeddedDocumentTask(PhotoPng, PhotoPng_SIZE).GetInfo());
		taskInfos.push_back(PngDecodingTask().GetInfo());
		taskInfos.push_back(PhotoFiltersTask().GetInfo());
	}
} // Elpida::Benchmarks::Image
