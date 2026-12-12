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

#ifndef ELPIDA_PHOTOFILTERSTASK_HPP
#define ELPIDA_PHOTOFILTERSTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include <vector>

namespace Elpida::Benchmarks::Image
{
	class PhotoFiltersTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		PhotoFiltersTask() = default;
		PhotoFiltersTask(const PhotoFiltersTask&) = delete;
		PhotoFiltersTask(PhotoFiltersTask&&) noexcept = delete;
		PhotoFiltersTask& operator=(const PhotoFiltersTask&) = delete;
		PhotoFiltersTask& operator=(PhotoFiltersTask&&) noexcept = delete;
		~PhotoFiltersTask() override;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		static constexpr int Channels = 4;
		static constexpr int StripRows = 16;
		static constexpr int Radius = 6;

		SharedPtr<AbstractTaskData> _input;
		SharedPtr<AbstractTaskData> _output;
		std::vector<unsigned char> _sharpened;
		std::vector<float> _strip;
		float _kernel[2 * Radius + 1]{};
		int _width = 0;
		int _height = 0;

		void BlurAndSharpen();
		void Downscale();

	};
} // Elpida::Benchmarks::Image

#endif //ELPIDA_PHOTOFILTERSTASK_HPP
