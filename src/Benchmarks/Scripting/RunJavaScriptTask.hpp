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

#ifndef ELPIDA_RUNJAVASCRIPTTASK_HPP
#define ELPIDA_RUNJAVASCRIPTTASK_HPP

#include "Elpida/Core/MicroTask.hpp"

#include "quickjs.h"


namespace Elpida::Benchmarks::Scripting
{
	class RunJavaScriptTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		RunJavaScriptTask() = default;
		RunJavaScriptTask(const RunJavaScriptTask&) = delete;
		RunJavaScriptTask(RunJavaScriptTask&&) noexcept = delete;
		RunJavaScriptTask& operator=(const RunJavaScriptTask&) = delete;
		RunJavaScriptTask& operator=(RunJavaScriptTask&&) noexcept = delete;
		~RunJavaScriptTask() override;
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
		JSRuntime* _runtime = nullptr;
		JSContext* _context = nullptr;
		JSValue _work = JS_UNDEFINED;		// the function that does one run
		JSValue _documents = JS_UNDEFINED;	// the Markdown documents
		JSValue _source = JS_UNDEFINED;		// marked's source, for acorn
		Size _processedSize = 0;

		void Evaluate(const char* code, Size size, const char* file);
		void ThrowException(const char* message);

	};
} // Elpida::Benchmarks::Scripting

#endif //ELPIDA_RUNJAVASCRIPTTASK_HPP
