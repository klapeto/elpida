/*
 *  Copyright (c) 2025  Ioannis Panagiotopoulos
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

//
// Created by klapeto on 15/12/2024.
//

#include "CompileWithClangTask.hpp"

#include <clang/Frontend/TextDiagnosticPrinter.h>
#include <llvm/Support/raw_os_ostream.h>
#include <llvm/Support/MemoryBuffer.h>
#include <clang/Lex/PreprocessorOptions.h>

namespace Elpida::Benchmarks::Compilation
{
    void CompileWithClangTask::Prepare(SharedPtr<AbstractTaskData> inputData)
    {
        _input = std::move(inputData);

        _sourceBuffer = llvm::MemoryBuffer::getMemBuffer(reinterpret_cast<const char*>(_input->GetData()));
        _compiler.getInvocation().getPreprocessorOpts().clearRemappedFiles();
        _compiler.getInvocation().getPreprocessorOpts().addRemappedFile("test.cpp", _sourceBuffer.get());
    }

    SharedPtr<AbstractTaskData> CompileWithClangTask::Finalize()
    {
        return std::move(_input);
    }

    Size CompileWithClangTask::GetProcessedDataSize() const
    {
        return 1;
    }

    void CompileWithClangTask::DoRunImpl(const CancellationToken& cancellationToken)
    {
        Exec([&]()
        {
            _compiler.setOutputStream(_compiler.createNullOutputFile());
            _compiler.ExecuteAction(_action);
        });
    }

    TaskInfo CompileWithClangTask::DoGetInfo() const
    {
        return TaskInfo("Clang compilation",
                        "Compiles a file with clang",
                        "Files",
                        "The compilation file throughput",
                        ResultType::Throughput,
                        true);
    }

    Size CompileWithClangTask::GetOperationsPerformedPerRun()
    {
        return 1;
    }

    UniquePtr<Task> CompileWithClangTask::DoDuplicate() const
    {
        return std::make_unique<CompileWithClangTask>();
    }

    CompileWithClangTask::CompileWithClangTask()
    {
        _diagnosticIds = new clang::DiagnosticIDs();
        _diagnosticOptions = new clang::DiagnosticOptions();
        _diagnosticsEngine = std::make_unique<clang::DiagnosticsEngine>(_diagnosticIds, _diagnosticOptions, new clang::TextDiagnosticPrinter(llvm::errs(), _diagnosticOptions.get()));

        // These are cc1 arguments: what the clang driver passes for `clang++ -O3 -c test.cpp -target x86_64-none-none`
        // (clang++ -### ...), minus paths, debug info and -disable-free (it would leak on every run). Without them
        // cc1 keeps the IR verifier on and value names in the IR, and runs no loop/SLP vectorizer.
        clang::CompilerInvocation::CreateFromArgs(_compiler.getInvocation(), {
                "-triple", "x86_64-none-none", "-O3", "-emit-obj", "-clear-ast-before-backend",
                "-disable-llvm-verifier", "-discard-value-names", "-mrelocation-model", "static",
                "-mframe-pointer=all", "-fmath-errno", "-ffp-contract=on", "-fno-rounding-math",
                "-mconstructor-aliases", "-funwind-tables=2", "-target-cpu", "x86-64", "-tune-cpu", "generic",
                "-fdeprecated-macro", "-fgnuc-version=4.2.1", "-fcxx-exceptions", "-fexceptions",
                "-vectorize-loops", "-vectorize-slp", "-faddrsig", "-x", "c++", "test.cpp"
        }, *_diagnosticsEngine);

        // The source buffer is remapped again for every run: the source manager must not free it after a compile.
        _compiler.getInvocation().getPreprocessorOpts().RetainRemappedFileBuffers = true;

        _compiler.setDiagnostics(new clang::DiagnosticsEngine(
                _diagnosticIds,
                _diagnosticOptions,
                new clang::TextDiagnosticPrinter(llvm::errs(), _diagnosticOptions.get()))
        );
    }
} // Elpida
