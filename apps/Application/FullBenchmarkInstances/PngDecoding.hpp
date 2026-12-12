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

#ifndef ELPIDA_PNGDECODING_HPP
#define ELPIDA_PNGDECODING_HPP

#include "Controllers/FullBenchmarkInstance.hpp"

namespace Elpida::Application
{
	class PngDecoding : public FullBenchmarkInstance
	{
	public:
		PngDecoding(const std::string& uuid,
				Score baseScore,
				bool multiThreaded,
				const BenchmarkModel& benchmark,
				const TimingModel& timingModel,
				const TopologyModel& topologyModel,
				const MemoryInfoModel& memoryInfoModel,
				const BenchmarkRunConfigurationModel& runConfigurationModel,
				BenchmarkExecutionService& executionService);

		PngDecoding(const PngDecoding&) = delete;
		PngDecoding(PngDecoding&&) noexcept = default;
		PngDecoding& operator=(const PngDecoding&) = delete;
		PngDecoding& operator=(PngDecoding&&) noexcept = delete;
		~PngDecoding() override = default;
	protected:
		void Configure() override;
	};

} // Elpida::Application

#endif //ELPIDA_PNGDECODING_HPP
