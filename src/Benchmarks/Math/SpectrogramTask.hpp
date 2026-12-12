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

#ifndef ELPIDA_SPECTROGRAMTASK_HPP
#define ELPIDA_SPECTROGRAMTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include <complex>
#include <vector>
#include "Elpida/Core/Float.hpp"

namespace Elpida::Benchmarks::Math
{
	class SpectrogramTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		SpectrogramTask() = default;
		SpectrogramTask(const SpectrogramTask&) = delete;
		SpectrogramTask(SpectrogramTask&&) noexcept = delete;
		SpectrogramTask& operator=(const SpectrogramTask&) = delete;
		SpectrogramTask& operator=(SpectrogramTask&&) noexcept = delete;
		~SpectrogramTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr std::size_t FrameSize = 2048;
		static constexpr std::size_t Hop = 512;
		static constexpr std::size_t Bins = FrameSize / 2 + 1;

		SharedPtr<AbstractTaskData> _input;
		SharedPtr<AbstractTaskData> _output;
		std::vector<Float> _window;
		std::vector<std::complex<Float>> _frame;

	};
} // Elpida::Benchmarks::Math

#endif //ELPIDA_SPECTROGRAMTASK_HPP
