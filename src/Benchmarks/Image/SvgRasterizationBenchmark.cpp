//  Copyright (c) 2024-2025  Ioannis Panagiotopoulos
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <https://www.gnu.org/licenses/>.

//
// Created by klapeto on 9/4/2024.
//

#include "SvgRasterizationBenchmark.hpp"

#include "ParseXmlTask.hpp"
#include "SvgParseTask.hpp"
#include "SvgRasterizationSetupTask.hpp"
#include "SvgDocumentGenerationTask.hpp"
#include "SvgRasterizationTask.hpp"
#include "Elpida/Core/BenchmarkRunContext.hpp"

namespace Elpida::Benchmarks::Image
{
	std::vector<TaskConfiguration> SvgRasterizationBenchmark::GetRequiredConfiguration() const
	{
		return {
				TaskConfiguration("SVG output scale", ConfigurationType::Float, "1.0"),
		};
	}

	std::vector<std::unique_ptr<Task>> SvgRasterizationBenchmark::GetTasks(BenchmarkRunContext& context) const
	{
		std::vector<std::unique_ptr<Task>> returnTasks;

		auto& configuration = context.GetConfiguration();

		returnTasks.push_back(CreateTask<SvgDocumentGenerationTask>());
		returnTasks.push_back(CreateTask<ParseXmlTask>());
		returnTasks.push_back(CreateTask<SvgParseTask>());
		returnTasks.push_back(CreateTask<SvgRasterizationSetupTask>(configuration.at(0).AsFloat(), true));
		returnTasks.push_back(CreateTask<SvgRasterizationTask>());

		return returnTasks;
	}

	void SvgRasterizationBenchmark::DoGetBenchmarkInfo(
			String& name,
			String& description,
			size_t& taskToUseAsScoreIndex,
			std::vector<TaskInfo>& taskInfos) const
	{
		name = "Svg Rasterization";
		description = "Rasterizes the built-in Svg document.";
		taskToUseAsScoreIndex = 4;

		taskInfos.push_back(SvgDocumentGenerationTask().GetInfo());
		taskInfos.push_back(ParseXmlTask().GetInfo());
		taskInfos.push_back(SvgParseTask().GetInfo());
		taskInfos.push_back(SvgRasterizationSetupTask(1.0, true).GetInfo());
		taskInfos.push_back(SvgRasterizationTask().GetInfo());
	}
} // Elpida