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

#ifndef ELPIDA_DECODEFLACTASK_HPP
#define ELPIDA_DECODEFLACTASK_HPP

#include "Elpida/Core/MicroTask.hpp"


namespace Elpida::Benchmarks::Audio
{
	class DecodeFlacTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		DecodeFlacTask() = default;
		DecodeFlacTask(const DecodeFlacTask&) = delete;
		DecodeFlacTask(DecodeFlacTask&&) noexcept = delete;
		DecodeFlacTask& operator=(const DecodeFlacTask&) = delete;
		DecodeFlacTask& operator=(DecodeFlacTask&&) noexcept = delete;
		~DecodeFlacTask() override;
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
} // Elpida::Benchmarks::Audio

#endif //ELPIDA_DECODEFLACTASK_HPP
