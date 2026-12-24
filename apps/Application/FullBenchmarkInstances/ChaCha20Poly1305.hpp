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

#ifndef ELPIDA_CHACHA20POLY1305_HPP
#define ELPIDA_CHACHA20POLY1305_HPP

#include "Controllers/FullBenchmarkInstance.hpp"

namespace Elpida::Application
{
	class ChaCha20Poly1305 : public FullBenchmarkInstance
	{
	public:
		ChaCha20Poly1305(const std::string& uuid,
				Score baseScore,
				bool multiThreaded,
				const BenchmarkModel& benchmark,
				const TimingModel& timingModel,
				const TopologyModel& topologyModel,
				const MemoryInfoModel& memoryInfoModel,
				const BenchmarkRunConfigurationModel& runConfigurationModel,
				BenchmarkExecutionService& executionService);

		ChaCha20Poly1305(const ChaCha20Poly1305&) = delete;
		ChaCha20Poly1305(ChaCha20Poly1305&&) noexcept = default;
		ChaCha20Poly1305& operator=(const ChaCha20Poly1305&) = delete;
		ChaCha20Poly1305& operator=(ChaCha20Poly1305&&) noexcept = delete;
		~ChaCha20Poly1305() override = default;
	protected:
		void Configure() override;
	};

} // Elpida::Application

#endif //ELPIDA_CHACHA20POLY1305_HPP
