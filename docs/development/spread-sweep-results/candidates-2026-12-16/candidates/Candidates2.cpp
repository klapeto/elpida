// TEST-ONLY candidate benchmarks, round 2 (out/claude/src-cand2, never in the repository). One MicroTask runs one
// workload single-threaded. Index = position in Candidates below.
#include "Workload.hpp"

#include "Elpida/Core/Benchmark.hpp"
#include "Elpida/Core/BenchmarkRunContext.hpp"
#include "Elpida/Core/MicroTask.hpp"

namespace Elpida::Benchmarks::Candidates2
{
	struct Candidate
	{
		const char* name;
		const char* unit;
		std::unique_ptr<Workload> (*make)();
	};

	static const Candidate Candidates[] = {
		{ "zstd decompression", "B", MakeZstdDecompress },
		{ "xz decompression", "B", MakeXzDecompress },
		{ "Chess search", "positions", MakeChessSearch },
		{ "Text shaping", "B", MakeTextShaping },
		{ "H.264 decoding", "frames", MakeH264Decode },
		{ "H.264 encoding", "frames", MakeX264Encode },
		{ "H.264 encoding (multi-threaded)", "frames", MakeX264EncodeMT },
		{ "Opus encoding", "B", MakeOpusEncode },
		{ "WebP encoding", "B", MakeWebpEncode },
		{ "Image classification", "inferences", MakeImageClassification },
		{ "Image classification 160 (memory check)", "inferences", MakeImageClassification160 },
		{ "Image classification 112 (memory check)", "inferences", MakeImageClassification112 },
		{ "Image classification (runtime kernels)", "inferences", MakeImageClassificationRt224 },
		{ "Image classification (runtime kernels) 160 (memory check)", "inferences", MakeImageClassificationRt160 },
		{ "Image classification (runtime kernels) 112 (memory check)", "inferences", MakeImageClassificationRt112 },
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
