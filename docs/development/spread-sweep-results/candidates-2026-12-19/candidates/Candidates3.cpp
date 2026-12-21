// TEST-ONLY candidate benchmarks, round 3 (out/claude/src-cand3, never in the repository). Indices:
// 0 sparse linear solver, 1 SAT solving: one MicroTask runs the workload single-threaded;
// 2 parallel spectrogram: the embedded recording, then the shared-chunk analysis (ShareInput for multi-thread).
#include "Workload.hpp"
#include "ParallelSpectrogram.hpp"
#include "EmbeddedDocumentTask.hpp"

#include "Elpida/Core/Benchmark.hpp"
#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "Elpida/Core/MicroTask.hpp"

namespace Elpida::Benchmarks::Candidates3
{
	extern const unsigned char SpectrogramInput[];
	extern const std::size_t SpectrogramInput_SIZE;

	struct Candidate
	{
		const char* name;
		const char* unit;
		std::unique_ptr<Workload> (*make)();
	};

	static const Candidate Candidates[] = {
		{ "Sparse linear solver", "iterations", MakeSparseSolver },
		{ "SAT solving", "solves", MakeSatSolver },
	};

	class CandidateTask : public MicroTask
	{
	public:
		explicit CandidateTask(int kind) : _kind(kind) { }
		void Prepare(SharedPtr<AbstractTaskData> inputData) override
		{
			_data = std::move(inputData);
			_w = Candidates[_kind].make();
		}
		SharedPtr<AbstractTaskData> Finalize() override
		{
			_w.reset();
			return std::move(_data);
		}
		Size GetProcessedDataSize() const override { return _w->Amount(); }
	protected:
		void DoRunImpl(const CancellationToken&) override
		{
			auto& w = *_w;
			Exec([&]() { w.Iterate(); });
		}
		TaskInfo DoGetInfo() const override
		{
			return { Candidates[_kind].name, "Test-only candidate", Candidates[_kind].unit, "Rate", ResultType::Throughput };
		}
		Size GetOperationsPerformedPerRun() override { return 1; }
		UniquePtr<Task> DoDuplicate() const override { return std::make_unique<CandidateTask>(_kind); }
	private:
		int _kind;
		SharedPtr<AbstractTaskData> _data;
		std::unique_ptr<Workload> _w;
	};

	class CandidateBenchmark : public Benchmark
	{
	public:
		explicit CandidateBenchmark(int kind) : _kind(kind) { }
		Vector<TaskConfiguration> GetRequiredConfiguration() const override { return {}; }
	protected:
		Vector<UniquePtr<Task>> GetTasks(BenchmarkRunContext&) const override
		{
			Vector<UniquePtr<Task>> tasks;
			tasks.push_back(CreateTask<CandidateTask>(_kind));
			return tasks;
		}
		void DoGetBenchmarkInfo(String& name, String& description, size_t& index, std::vector<TaskInfo>& infos) const override
		{
			name = Candidates[_kind].name;
			description = "Test-only candidate";
			index = 0;
			infos.push_back(CandidateTask(_kind).GetInfo());
		}
	private:
		int _kind;
	};

	class ParallelSpectrogramBenchmark : public Benchmark
	{
	public:
		Vector<TaskConfiguration> GetRequiredConfiguration() const override { return {}; }
	protected:
		Vector<UniquePtr<Task>> GetTasks(BenchmarkRunContext&) const override
		{
			Vector<UniquePtr<Task>> tasks;
			tasks.push_back(CreateTask<EmbeddedDocumentTask>(SpectrogramInput, SpectrogramInput_SIZE));
			tasks.push_back(CreateTask<ParallelSpectrogramTask>());
			return tasks;
		}
		void DoGetBenchmarkInfo(String& name, String& description, size_t& index, std::vector<TaskInfo>& infos) const override
		{
			name = "Parallel spectrogram";
			description = "Test-only candidate";
			index = 1;
			infos.push_back(EmbeddedDocumentTask(SpectrogramInput, SpectrogramInput_SIZE).GetInfo());
			infos.push_back(ParallelSpectrogramTask().GetInfo());
		}
	};

	std::size_t CandidateCount() { return sizeof Candidates / sizeof Candidates[0] + 1; }
	Benchmark* NewCandidate(int kind)
	{
		if (kind < 2) return new CandidateBenchmark(kind);
		return new ParallelSpectrogramBenchmark();
	}
}
