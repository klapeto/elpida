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

#include "RouteFindingTask.hpp"

#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Optimization.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace Elpida::Benchmarks::Math
{
	RouteFindingTask::~RouteFindingTask() = default;

	void RouteFindingTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);

		// The road network as text (Assets/README.md): "nodes segments", a "latitude longitude" line per node (in 1e-7
		// degrees) and a "node node" line per road segment
		// Copied: strtoul/strtol need a NUL after the last number, and the embedded document ends where its size says
		const std::string document(reinterpret_cast<const char*>(_input->GetData()), _input->GetSize());
		const char* text = document.c_str();
		char* end;
		const auto nodeCount = static_cast<std::size_t>(std::strtoul(text, &end, 10));
		const auto segmentCount = static_cast<std::size_t>(std::strtoul(end, &end, 10));
		if (nodeCount < 2 || segmentCount == 0)
		{
			throw ElpidaException("RouteFindingTask requires a road network");
		}

		// Positions in metres on a local flat projection
		const double metresPerDegree = 111195.0;
		const double longitudeScale = std::cos(52.2 * 3.14159265358979323846 / 180.0);
		_x.resize(nodeCount);
		_y.resize(nodeCount);
		for (std::size_t i = 0; i < nodeCount; ++i)
		{
			const double latitude = static_cast<double>(std::strtol(end, &end, 10)) * 1e-7;
			const double longitude = static_cast<double>(std::strtol(end, &end, 10)) * 1e-7;
			_y[i] = static_cast<float>(latitude * metresPerDegree);
			_x[i] = static_cast<float>(longitude * metresPerDegree * longitudeScale);
		}

		// Both directions of every segment, grouped by start node
		std::vector<std::pair<std::uint32_t, std::uint32_t>> edges;
		edges.reserve(segmentCount * 2);
		for (std::size_t i = 0; i < segmentCount; ++i)
		{
			const auto a = static_cast<std::uint32_t>(std::strtoul(end, &end, 10));
			const auto b = static_cast<std::uint32_t>(std::strtoul(end, &end, 10));
			if (a >= nodeCount || b >= nodeCount)
			{
				throw ElpidaException("RouteFindingTask: road segment with an unknown node");
			}
			edges.emplace_back(a, b);
			edges.emplace_back(b, a);
		}
		_firstEdge.assign(nodeCount + 1, 0);
		for (auto& edge: edges)
		{
			_firstEdge[edge.first + 1]++;
		}
		for (std::size_t i = 0; i < nodeCount; ++i)
		{
			_firstEdge[i + 1] += _firstEdge[i];
		}
		_edgeTarget.resize(edges.size());
		_edgeLength.resize(edges.size());
		auto next = _firstEdge;
		for (auto& edge: edges)
		{
			const auto k = next[edge.first]++;
			_edgeTarget[k] = edge.second;
			_edgeLength[k] = std::hypot(_x[edge.first] - _x[edge.second], _y[edge.first] - _y[edge.second]);
		}

		_distance.resize(nodeCount);
		_visited.assign(nodeCount, 0);
		_search = 0;

		// Fixed pseudo-random origins and destinations
		std::uint32_t seed = 12345;
		_queries.clear();
		for (int i = 0; i < Queries; ++i)
		{
			seed = seed * 1664525u + 1013904223u;
			const auto from = static_cast<std::uint32_t>((seed >> 8) % nodeCount);
			seed = seed * 1664525u + 1013904223u;
			const auto to = static_cast<std::uint32_t>((seed >> 8) % nodeCount);
			_queries.emplace_back(from, to);
		}
	}

	SharedPtr<AbstractTaskData> RouteFindingTask::Finalize()
	{
		return std::move(_input);
	}

	Size RouteFindingTask::GetProcessedDataSize() const
	{
		return Queries;
	}

	float RouteFindingTask::FindRoute(std::uint32_t from, std::uint32_t to)
	{
		// A* with the straight-line distance as the heuristic. _visited marks the nodes reached in this search, so
		// nothing has to be cleared between searches
		const auto search = ++_search;
		const auto heuristic = [&](std::uint32_t node)
		{
			return std::hypot(_x[node] - _x[to], _y[node] - _y[to]);
		};
		const auto later = [](const std::pair<float, std::uint32_t>& a, const std::pair<float, std::uint32_t>& b)
		{
			return a.first > b.first;
		};

		_queue.clear();
		_distance[from] = 0.0f;
		_visited[from] = search;
		_queue.emplace_back(heuristic(from), from);
		while (!_queue.empty())
		{
			std::pop_heap(_queue.begin(), _queue.end(), later);
			const auto [estimate, node] = _queue.back();
			_queue.pop_back();
			if (node == to)
			{
				return _distance[to];
			}
			if (estimate - heuristic(node) > _distance[node] + 0.01f)
			{
				continue;	// a shorter way to this node was found after this entry was queued
			}
			for (auto k = _firstEdge[node]; k < _firstEdge[node + 1]; ++k)
			{
				const auto neighbour = _edgeTarget[k];
				const float distance = _distance[node] + _edgeLength[k];
				if (_visited[neighbour] != search || distance < _distance[neighbour])
				{
					_visited[neighbour] = search;
					_distance[neighbour] = distance;
					_queue.emplace_back(distance + heuristic(neighbour), neighbour);
					std::push_heap(_queue.begin(), _queue.end(), later);
				}
			}
		}
		return -1.0f;
	}

	void RouteFindingTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			float total = 0.0f;
			for (auto& query: _queries)
			{
				total += FindRoute(query.first, query.second);
			}
			_totalLength = total;
			DoNotOptimize(_totalLength);
		});
	}

	TaskInfo RouteFindingTask::DoGetInfo() const
	{
		return {
				"Route finding",
				"Finds shortest routes on a road network with A*",
				"Routes",
				"The rate of route finding",
				ResultType::Throughput
		};
	}

	Size RouteFindingTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> RouteFindingTask::DoDuplicate() const
	{
		return std::make_unique<RouteFindingTask>();
	}
} // Elpida::Benchmarks::Math
