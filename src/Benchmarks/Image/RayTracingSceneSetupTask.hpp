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

#ifndef ELPIDA_RAYTRACINGSCENESETUPTASK_HPP
#define ELPIDA_RAYTRACINGSCENESETUPTASK_HPP

#include "Elpida/Core/Task.hpp"

namespace Elpida::Benchmarks::Image
{
	// Builds the ray tracing job (scene, camera, framebuffer). Not measured.
	class RayTracingSceneSetupTask final : public Task
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		[[nodiscard]]
		ConcurrencyMode GetAllowedConcurrency() const override
		{
			return ConcurrencyMode::None;
		}

		explicit RayTracingSceneSetupTask(std::size_t minimumSize);
		~RayTracingSceneSetupTask() override = default;
	protected:
		void DoRun() override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<AbstractTaskData> _inputData;
		SharedPtr<AbstractTaskData> _outputData;
		std::size_t _minimumSize;
	};
}

#endif //ELPIDA_RAYTRACINGSCENESETUPTASK_HPP
