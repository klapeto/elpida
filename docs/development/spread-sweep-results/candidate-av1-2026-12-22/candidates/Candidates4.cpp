// TEST-ONLY candidate benchmarks, round 4 (out/claude/src-cand4, never in the repository). Indices:
// 0 AV1 decoding 1080p, 1 AV1 decoding 720p, 2 AV1 encoding 720p video call, 3 AV1 encoding 720p file, 4 image classification int8,
// 5 image classification float (round 2 runtime kernels), 6 SGP4 pass prediction (double), 7 GP regression (double), 8 GP regression BLAS-style: one MicroTask runs the workload single-threaded.
#include "Workload.hpp"

#include "Elpida/Core/Benchmark.hpp"
#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "Elpida/Core/MicroTask.hpp"

namespace Elpida::Benchmarks::Candidates4
{
	struct Candidate
	{
		const char* name;
		const char* unit;
		std::unique_ptr<Workload> (*make)();
	};

	static const Candidate Candidates[] = {
		{ "AV1 decoding 1080p", "frames", MakeAv1Decode1080 },
		{ "AV1 decoding 720p", "frames", MakeAv1Decode720 },
		{ "AV1 encoding 720p video call", "frames", MakeAv1EncodeRealtime },
		{ "AV1 encoding 720p file", "frames", MakeAv1EncodeGood },
		{ "Image classification int8", "inferences", MakeImageClassificationInt8 },
		{ "Image classification float (runtime kernels)", "inferences", MakeImageClassificationRt224 },
		{ "Satellite pass prediction (SGP4)", "positions", MakeSgp4Pass },
		{ "Gaussian-process regression", "fits", MakeGpRegression },
		{ "Gaussian-process regression (BLAS-style)", "fits", MakeGpRegressionBlas },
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

	std::size_t CandidateCount() { return sizeof Candidates / sizeof Candidates[0]; }
	Benchmark* NewCandidate(int kind) { return new CandidateBenchmark(kind); }
}
