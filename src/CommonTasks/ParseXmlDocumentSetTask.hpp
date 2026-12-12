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

#ifndef ELPIDA_PARSEXMLDOCUMENTSETTASK_HPP
#define ELPIDA_PARSEXMLDOCUMENTSETTASK_HPP

#include "Elpida/Core/MicroTask.hpp"
#include "Elpida/Xml/XmlElement.hpp"
#include "DocumentSetTaskData.hpp"

namespace Elpida
{
	/// Parses the XML documents of a DocumentSetTaskData in turn, one per iteration.
	class ParseXmlDocumentSetTask : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		ParseXmlDocumentSetTask() = default;
		~ParseXmlDocumentSetTask() override = default;
	protected:
		void DoRunImpl(const CancellationToken& cancellationToken) override;

		[[nodiscard]]
		TaskInfo DoGetInfo() const override;

		[[nodiscard]]
		Size GetOperationsPerformedPerRun() override;

		[[nodiscard]]
		UniquePtr<Task> DoDuplicate() const override;
	private:
		SharedPtr<DocumentSetTaskData> _documents;
		XmlElement _parsedElement;
	};
} // Elpida

#endif //ELPIDA_PARSEXMLDOCUMENTSETTASK_HPP
