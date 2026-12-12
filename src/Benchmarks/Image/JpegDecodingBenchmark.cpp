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

#include "JpegDecodingBenchmark.hpp"

#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "EmbeddedDocumentTask.hpp"
#include "DecodeJpegTask.hpp"

namespace Elpida::Benchmarks::Image
{
	// A photo (Buzz Aldrin on the Moon, NASA AS11-40-5903, public domain), embedded at build time from Assets/
	extern const unsigned char PhotoJpeg[];
	extern const std::size_t PhotoJpeg_SIZE;


	Vector<TaskConfiguration> JpegDecodingBenchmark::GetRequiredConfiguration() const
	{
		return {};
	}

	Vector<UniquePtr<Task>> JpegDecodingBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		Vector<UniquePtr<Task>> tasks;
		tasks.push_back(CreateTask<EmbeddedDocumentTask>(PhotoJpeg, PhotoJpeg_SIZE));
		tasks.push_back(CreateTask<DecodeJpegTask>());
		return tasks;
	}

	void JpegDecodingBenchmark::DoGetBenchmarkInfo(String& name, String& description, size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "JPEG decoding";
		description = "Decodes a photo (1024x1030 JPEG, quality 85, 269 KB) to RGB pixels with stb_image";
		taskToUseAsScoreIndex = 1;

		taskInfos.push_back(EmbeddedDocumentTask(PhotoJpeg, PhotoJpeg_SIZE).GetInfo());
		taskInfos.push_back(DecodeJpegTask().GetInfo());
	}
} // Elpida::Benchmarks::Image
