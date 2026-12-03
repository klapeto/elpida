/*
 *  Copyright (c) 2024-2025  Ioannis Panagiotopoulos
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

#ifndef ELPIDA_MATRIXMULTIPLICATION32TASK_HPP
#define ELPIDA_MATRIXMULTIPLICATION32TASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Core/Float.hpp"
#include "Elpida/Math/Matrix.hpp"

namespace Elpida::Benchmarks::Math
{
	class MatrixMultiplication32Task : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		MatrixMultiplication32Task() = default;
		~MatrixMultiplication32Task() override = default;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		Elpida::Math::Matrix<Float, 32, 32> _matrix;
		Elpida::Math::Matrix<Float, 32, 32> _a;
		Elpida::Math::Matrix<Float, 32, 32> _b;
		SharedPtr<AbstractTaskData> _inputData;
	};

}

#endif //ELPIDA_MATRIXMULTIPLICATION32TASK_HPP
