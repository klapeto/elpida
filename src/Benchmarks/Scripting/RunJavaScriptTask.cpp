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

#include "RunJavaScriptTask.hpp"

#include "DocumentSetTaskData.hpp"
#include "Elpida/Core/ElpidaException.hpp"

#include "quickjs.h"

#include <string>

namespace Elpida::Benchmarks::Scripting
{
	// The documents of the input set
	static constexpr std::size_t MarkedSource = 0;
	static constexpr std::size_t AcornSource = 1;
	static constexpr std::size_t MarkdownDocuments = 2;

	// One run: marked renders each Markdown document (NUL-separated) to HTML, then acorn parses marked's source
	static const char WorkFunction[] =
			"globalThis.work = function (documents, source) {\n"
			"    let length = 0;\n"
			"    for (const document of documents.split('\\0')) length += marked.parse(document).length;\n"
			"    return length + acorn.parse(source, { ecmaVersion: 'latest' }).body.length;\n"
			"};\n";

	void RunJavaScriptTask::ThrowException(const char* message)
	{
		JSValue exception = JS_GetException(_context);
		const char* text = JS_ToCString(_context, exception);
		std::string details = text != nullptr ? text : "unknown error";
		JS_FreeCString(_context, text);
		JS_FreeValue(_context, exception);
		throw ElpidaException(message, details);
	}

	void RunJavaScriptTask::Evaluate(const char* code, Size size, const char* file)
	{
		JSValue result = JS_Eval(_context, code, size, file, JS_EVAL_TYPE_GLOBAL);
		if (JS_IsException(result))
		{
			ThrowException("JavaScript evaluation failed: ");
		}
		JS_FreeValue(_context, result);
	}

	RunJavaScriptTask::~RunJavaScriptTask()
	{
		if (_context != nullptr)
		{
			JS_FreeValue(_context, _work);
			JS_FreeValue(_context, _documents);
			JS_FreeValue(_context, _source);
			JS_FreeContext(_context);
		}
		if (_runtime != nullptr)
		{
			JS_FreeRuntime(_runtime);
		}
	}

	void RunJavaScriptTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		auto documents = std::dynamic_pointer_cast<DocumentSetTaskData>(inputData);
		if (documents == nullptr || documents->GetDocumentCount() != 3)
		{
			throw ElpidaException("RunJavaScriptTask requires a DocumentSetTaskData input with marked, acorn and the documents");
		}
		_input = std::move(inputData);

		_runtime = JS_NewRuntime();
		_context = _runtime != nullptr ? JS_NewContext(_runtime) : nullptr;
		if (_context == nullptr)
		{
			throw ElpidaException("Failed to create the JavaScript context");
		}
		// JS_Eval needs the source to end with a NUL: the set has it after its last document only
		const std::string marked(documents->GetDocument(MarkedSource), documents->GetDocumentSize(MarkedSource));
		const std::string acorn(documents->GetDocument(AcornSource), documents->GetDocumentSize(AcornSource));
		Evaluate(marked.c_str(), marked.size(), "marked.umd.js");
		Evaluate(acorn.c_str(), acorn.size(), "acorn.js");
		Evaluate(WorkFunction, sizeof(WorkFunction) - 1, "work.js");

		JSValue global = JS_GetGlobalObject(_context);
		_work = JS_GetPropertyStr(_context, global, "work");
		JS_FreeValue(_context, global);
		_documents = JS_NewStringLen(_context, documents->GetDocument(MarkdownDocuments),
				documents->GetDocumentSize(MarkdownDocuments));
		_source = JS_NewStringLen(_context, marked.data(), marked.size());
		_processedSize = documents->GetDocumentSize(MarkdownDocuments) + marked.size();
	}

	SharedPtr<AbstractTaskData> RunJavaScriptTask::Finalize()
	{
		return std::move(_input);
	}

	Size RunJavaScriptTask::GetProcessedDataSize() const
	{
		return _processedSize;
	}

	void RunJavaScriptTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		JSValue arguments[2] = { _documents, _source };
		const JSValue work = _work;
		Exec([&]()
		{
			JSValue result = JS_Call(_context, work, JS_UNDEFINED, 2, arguments);
			if (JS_IsException(result))
			{
				ThrowException("JavaScript run failed: ");
			}
			JS_FreeValue(_context, result);
		});
	}

	TaskInfo RunJavaScriptTask::DoGetInfo() const
	{
		return {
				"JavaScript",
				"Renders Markdown to HTML with marked and parses JavaScript with acorn, in QuickJS",
				"B",
				"The rate of processing (Markdown and JavaScript bytes)",
				ResultType::Throughput
		};
	}

	Size RunJavaScriptTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> RunJavaScriptTask::DoDuplicate() const
	{
		return std::make_unique<RunJavaScriptTask>();
	}
} // Elpida::Benchmarks::Scripting
