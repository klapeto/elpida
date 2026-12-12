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

#ifndef ELPIDA_ROUTEFINDINGTASK_HPP
#define ELPIDA_ROUTEFINDINGTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include <cstdint>
#include <utility>
#include <vector>

namespace Elpida::Benchmarks::Math
{
	class RouteFindingTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		RouteFindingTask() = default;
		RouteFindingTask(const RouteFindingTask&) = delete;
		RouteFindingTask(RouteFindingTask&&) noexcept = delete;
		RouteFindingTask& operator=(const RouteFindingTask&) = delete;
		RouteFindingTask& operator=(RouteFindingTask&&) noexcept = delete;
		~RouteFindingTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr int Queries = 50;

		SharedPtr<AbstractTaskData> _input;
		std::vector<float> _x;
		std::vector<float> _y;
		std::vector<std::uint32_t> _firstEdge;
		std::vector<std::uint32_t> _edgeTarget;
		std::vector<float> _edgeLength;
		std::vector<float> _distance;
		std::vector<std::uint32_t> _visited;
		std::vector<std::pair<float, std::uint32_t>> _queue;
		std::vector<std::pair<std::uint32_t, std::uint32_t>> _queries;
		std::uint32_t _search = 0;
		float _totalLength = 0.0f;

		float FindRoute(std::uint32_t from, std::uint32_t to);

	};
} // Elpida::Benchmarks::Math

#endif //ELPIDA_ROUTEFINDINGTASK_HPP
