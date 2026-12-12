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

#ifndef ELPIDA_EMBEDDEDDOCUMENTSETTASK_HPP
#define ELPIDA_EMBEDDEDDOCUMENTSETTASK_HPP

#include "Elpida/Core/Task.hpp"

namespace Elpida
{
	/// Copies a built-in document set (see EmbedFileSet.cmake) into a DocumentSetTaskData, as the input of the next task.
	class EmbeddedDocumentSetTask : public Task
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;
		SharedPtr<AbstractTaskData> Finalize() override;
		Size GetProcessedDataSize() const override;

		/// offsets: count + 1 entries, document i is [offsets[i], offsets[i + 1]) of data; both must outlive the task
		EmbeddedDocumentSetTask(const unsigned char* data, const std::size_t* offsets, std::size_t count);
		~EmbeddedDocumentSetTask() override = default;
	protected:
		TaskInfo DoGetInfo() const override;
		void DoRun() override;
		UniquePtr<Task> DoDuplicate() const override;
	private:
		std::shared_ptr<AbstractTaskData> _outputData;
		const unsigned char* _data;
		const std::size_t* _offsets;
		std::size_t _count;
	};

} // Elpida

#endif //ELPIDA_EMBEDDEDDOCUMENTSETTASK_HPP
