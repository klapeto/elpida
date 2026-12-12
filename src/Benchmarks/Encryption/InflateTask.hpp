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

#ifndef ELPIDA_INFLATETASK_HPP
#define ELPIDA_INFLATETASK_HPP

#include "Elpida/Core/Task.hpp"

namespace Elpida::Benchmarks::Encryption
{
	/// Decompresses a zlib stream (the embedded archive) once, as the input of the next task. Not timed.
	class InflateTask final : public Task
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		InflateTask() = default;
		~InflateTask() override = default;
	protected:
		void DoRun() override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _input;
		SharedPtr<AbstractTaskData> _output;
	};
} // Elpida::Benchmarks::Encryption

#endif //ELPIDA_INFLATETASK_HPP
