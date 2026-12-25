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

#include "TiledSvgRasterization.hpp"
#include "Elpida/Platform/OsUtilities.hpp"
#include "Models/Benchmark/BenchmarkModel.hpp"

namespace Elpida::Application
{
	TiledSvgRasterization::TiledSvgRasterization(const std::string& uuid,
			Score baseScore,
			bool multiThreaded,
			const BenchmarkModel& benchmark,
			const TimingModel& timingModel,
			const TopologyModel& topologyModel,
			const MemoryInfoModel& memoryInfoModel,
			const BenchmarkRunConfigurationModel& runConfigurationModel,
			BenchmarkExecutionService& executionService)
			:FullBenchmarkInstance("Tiled SVG Rasterization", uuid, baseScore, multiThreaded, benchmark, timingModel,
			topologyModel,
			memoryInfoModel,
			runConfigurationModel,
			executionService)
	{
	}

	void TiledSvgRasterization::Configure()
	{
		_benchmark.GetConfigurations()[0].SetValue("1");	// shape count
		_benchmark.GetConfigurations()[1].SetValue("0.25");	// scale: a 256x256 image, 256 tiles of 16x16
		_benchmark.GetConfigurations()[2].SetValue("32");	// sub samples
		_benchmark.GetConfigurations()[3].SetValue("16");	// tile size
		_benchmark.GetConfigurations()[4].SetValue("64");	// threads per image: one canvas per 64 threads
	}

	ConcurrencyMode TiledSvgRasterization::GetMultiThreadConcurrencyMode() const
	{
		return ConcurrencyMode::ChunkInput;	// all threads share the tiles of one image
	}
} // Elpida::Application
