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

#ifndef ELPIDA_DECODEPNGTASK_HPP
#define ELPIDA_DECODEPNGTASK_HPP

#include "Elpida/Core/MicroTask.hpp"


namespace Elpida::Benchmarks::Image
{
	class DecodePngTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		DecodePngTask() = default;
		DecodePngTask(const DecodePngTask&) = delete;
		DecodePngTask(DecodePngTask&&) noexcept = delete;
		DecodePngTask& operator=(const DecodePngTask&) = delete;
		DecodePngTask& operator=(DecodePngTask&&) noexcept = delete;
		~DecodePngTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _input;
		SharedPtr<AbstractTaskData> _output;

	};
} // Elpida::Benchmarks::Image

#endif //ELPIDA_DECODEPNGTASK_HPP
