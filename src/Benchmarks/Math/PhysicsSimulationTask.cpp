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

#include "PhysicsSimulationTask.hpp"

#include "box2d/box2d.h"

namespace Elpida::Benchmarks::Math
{
	// The scene: a pyramid of boxes on the ground and circles dropped on it, simulated for 2 seconds at 60 Hz. Sized
	// to stay in the caches of small CPUs (docs/development/spread-sweep-results/candidates-2026-12-12)
	static constexpr int PyramidRows = 15;					// 120 boxes
	static constexpr int Circles = 50;
	static constexpr int Steps = 120;
	static constexpr int SubSteps = 4;
	static constexpr float TimeStep = 1.0f / 60.0f;

	PhysicsSimulationTask::~PhysicsSimulationTask() = default;

	void PhysicsSimulationTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		_input = std::move(inputData);
	}

	SharedPtr<AbstractTaskData> PhysicsSimulationTask::Finalize()
	{
		return std::move(_input);
	}

	Size PhysicsSimulationTask::GetProcessedDataSize() const
	{
		return 1;
	}

	static void Simulate()
	{
		b2WorldDef worldDef = b2DefaultWorldDef();
		worldDef.workerCount = 1;
		b2WorldId world = b2CreateWorld(&worldDef);

		b2ShapeDef shapeDef = b2DefaultShapeDef();
		b2BodyDef groundDef = b2DefaultBodyDef();
		b2BodyId ground = b2CreateBody(world, &groundDef);
		b2Polygon groundBox = b2MakeBox(100.0f, 1.0f);
		b2CreatePolygonShape(ground, &shapeDef, &groundBox);

		b2Polygon box = b2MakeBox(0.5f, 0.5f);
		for (int row = 0; row < PyramidRows; ++row)
		{
			for (int i = 0; i < PyramidRows - row; ++i)
			{
				b2BodyDef bodyDef = b2DefaultBodyDef();
				bodyDef.type = b2_dynamicBody;
				bodyDef.position = { (static_cast<float>(i) - static_cast<float>(PyramidRows - row) * 0.5f) * 1.05f,
									 1.5f + static_cast<float>(row) };
				b2BodyId body = b2CreateBody(world, &bodyDef);
				b2CreatePolygonShape(body, &shapeDef, &box);
			}
		}

		b2Circle circle = { { 0.0f, 0.0f }, 0.4f };
		for (int i = 0; i < Circles; ++i)
		{
			b2BodyDef bodyDef = b2DefaultBodyDef();
			bodyDef.type = b2_dynamicBody;
			bodyDef.position = { -15.0f + static_cast<float>(i % 20) * 1.5f, 40.0f + static_cast<float>(i / 20) * 1.5f };
			b2BodyId body = b2CreateBody(world, &bodyDef);
			b2CreateCircleShape(body, &shapeDef, &circle);
		}

		for (int step = 0; step < Steps; ++step)
		{
			b2World_Step(world, TimeStep, SubSteps);
		}
		b2DestroyWorld(world);
	}

	void PhysicsSimulationTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			Simulate();
		});
	}

	TaskInfo PhysicsSimulationTask::DoGetInfo() const
	{
		return {
				"Physics simulation",
				"Builds a scene of boxes and circles and simulates it for 2 seconds with Box2D",
				"Simulations",
				"The rate of simulation",
				ResultType::Throughput
		};
	}

	Size PhysicsSimulationTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> PhysicsSimulationTask::DoDuplicate() const
	{
		return std::make_unique<PhysicsSimulationTask>();
	}
} // Elpida::Benchmarks::Math
