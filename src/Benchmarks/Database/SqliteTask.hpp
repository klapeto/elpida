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

#ifndef ELPIDA_SQLITETASK_HPP
#define ELPIDA_SQLITETASK_HPP

#include "Elpida/Core/MicroTask.hpp"

#include "sqlite3.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Elpida::Benchmarks::Database
{
	class SqliteTask final : public MicroTask
	{
	public:
		void Prepare(SharedPtr<AbstractTaskData> inputData) override;

		[[nodiscard]]
		SharedPtr<AbstractTaskData> Finalize() override;

		[[nodiscard]]
		Size GetProcessedDataSize() const override;

		SqliteTask() = default;
		SqliteTask(const SqliteTask&) = delete;
		SqliteTask(SqliteTask&&) noexcept = delete;
		SqliteTask& operator=(const SqliteTask&) = delete;
		SqliteTask& operator=(SqliteTask&&) noexcept = delete;
		~SqliteTask() override;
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
		sqlite3* _database = nullptr;
		sqlite3_stmt* _lookup = nullptr;
		sqlite3_stmt* _range = nullptr;
		sqlite3_stmt* _aggregate = nullptr;
		sqlite3_stmt* _search = nullptr;
		sqlite3_stmt* _update = nullptr;
		sqlite3_stmt* _insert = nullptr;
		sqlite3_stmt* _delete = nullptr;
		std::vector<std::string> _names;
		std::vector<std::string> _types;
		std::uint32_t _seed = 0;

		void Execute(const char* sql);
		sqlite3_stmt* PrepareStatement(const char* sql);
		std::uint32_t Next();
		void RunWorkload();

	};
} // Elpida::Benchmarks::Database

#endif //ELPIDA_SQLITETASK_HPP
