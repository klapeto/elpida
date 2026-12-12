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

#include "DecodeFlacTask.hpp"

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/RawTaskData.hpp"

#include "dr_flac.h"

namespace Elpida::Benchmarks::Audio
{
	DecodeFlacTask::~DecodeFlacTask() = default;

	void DecodeFlacTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
		drflac* flac = drflac_open_memory(_input->GetData(), _input->GetSize(), nullptr);
		if (flac == nullptr)
		{
			throw ElpidaException("Failed to read the FLAC stream");
		}
		_output = std::make_shared<RawTaskData>(_input->GetAllocator());
		_output->Allocate(static_cast<Size>(flac->totalPCMFrameCount) * flac->channels * sizeof(drflac_int16));
		drflac_close(flac);
	}

	SharedPtr<AbstractTaskData> DecodeFlacTask::Finalize()
	{
		return std::move(_output);
	}

	Size DecodeFlacTask::GetProcessedDataSize() const
	{
		return _input->GetSize();
	}

	void DecodeFlacTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		const auto input = _input->GetData();
		const auto inputSize = _input->GetSize();
		const auto output = reinterpret_cast<drflac_int16*>(_output->GetData());
		Exec([&]()
		{
			drflac* flac = drflac_open_memory(input, inputSize, nullptr);
			if (flac == nullptr)
			{
				throw ElpidaException("Failed to read the FLAC stream");
			}
			const auto frames = flac->totalPCMFrameCount;
			const auto decoded = drflac_read_pcm_frames_s16(flac, frames, output);
			drflac_close(flac);
			if (decoded != frames)
			{
				throw ElpidaException("Failed to decode the FLAC stream");
			}
		});
	}

	TaskInfo DecodeFlacTask::DoGetInfo() const
	{
		return {
				"FLAC decoding",
				"Decodes a FLAC stream to 16-bit PCM with dr_flac",
				"B",
				"The rate of decoding (FLAC bytes)",
				ResultType::Throughput
		};
	}

	Size DecodeFlacTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> DecodeFlacTask::DoDuplicate() const
	{
		return std::make_unique<DecodeFlacTask>();
	}
} // Elpida::Benchmarks::Audio
