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

#include "SqliteTask.hpp"

#include "DocumentSetTaskData.hpp"
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Optimization.hpp"

#include "sqlite3.h"

#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace Elpida::Benchmarks::Database
{
	// Statements per workload: 500 lookups, 50 range queries, 5 aggregates, 50 full-text searches, 200 updates,
	// 200 inserts and 1 delete
	static constexpr Size StatementsPerWorkload = 1006;

	static const char* const SearchTerms[] = {
			"pride", "prejudice", "Darcy", "Elizabeth", "Bingley", "Pemberley", "marriage", "letter", "sister", "ball",
			"Wickham", "Lydia", "Collins", "Netherfield", "fortune", "dance", "officer", "Lady Catherine", "Longbourn",
			"happiness", "\"good humour\"", "proud OR vain", "Jane NEAR Bingley", "aunt", "regiment"
	};

	static std::vector<std::string_view> Split(std::string_view text, char separator)
	{
		std::vector<std::string_view> parts;
		std::size_t start = 0, end;
		while ((end = text.find(separator, start)) != std::string_view::npos)
		{
			parts.push_back(text.substr(start, end - start));
			start = end + 1;
		}
		if (start < text.size())
		{
			parts.push_back(text.substr(start));
		}
		return parts;
	}

	static void Step(sqlite3_stmt* statement)
	{
		int status;
		while ((status = sqlite3_step(statement)) == SQLITE_ROW)
		{
			int value = sqlite3_column_int(statement, 0);
			DoNotOptimize(value);
		}
		if (status != SQLITE_DONE)
		{
			throw ElpidaException("SQLite statement failed: ", sqlite3_errstr(status));
		}
		sqlite3_reset(statement);
	}

	void SqliteTask::Execute(const char* sql)
	{
		char* error = nullptr;
		if (sqlite3_exec(_database, sql, nullptr, nullptr, &error) != SQLITE_OK)
		{
			std::string message = error != nullptr ? error : sql;
			sqlite3_free(error);
			throw ElpidaException("SQLite failed: ", message);
		}
	}

	sqlite3_stmt* SqliteTask::PrepareStatement(const char* sql)
	{
		sqlite3_stmt* statement = nullptr;
		if (sqlite3_prepare_v2(_database, sql, -1, &statement, nullptr) != SQLITE_OK)
		{
			throw ElpidaException("SQLite failed: ", sqlite3_errmsg(_database));
		}
		return statement;
	}

	std::uint32_t SqliteTask::Next()
	{
		_seed = _seed * 1664525u + 1013904223u;
		return _seed >> 8;
	}

	SqliteTask::~SqliteTask()
	{
		for (auto statement: { _lookup, _range, _aggregate, _search, _update, _insert, _delete })
		{
			sqlite3_finalize(statement);
		}
		sqlite3_close(_database);
	}

	void SqliteTask::Prepare(SharedPtr<AbstractTaskData> inputData)
	{
		auto documents = std::dynamic_pointer_cast<DocumentSetTaskData>(inputData);
		if (documents == nullptr || documents->GetDocumentCount() != 2)
		{
			throw ElpidaException("SqliteTask requires a DocumentSetTaskData input with the bills and the book");
		}
		_input = std::move(inputData);

		// An application database in memory: bills(name, type, number, version, session, size, modified) from the
		// listing of the bills of the 119th US Congress, and the paragraphs of a book in a full-text index
		if (sqlite3_open(":memory:", &_database) != SQLITE_OK)
		{
			throw ElpidaException("Failed to open the SQLite database");
		}
		Execute("CREATE TABLE bills(name TEXT PRIMARY KEY, type TEXT, number INTEGER, version TEXT, session INTEGER, "
				"size INTEGER, modified TEXT);"
				"CREATE INDEX bills_type_number ON bills(type, number);"
				"CREATE VIRTUAL TABLE book USING fts5(paragraph);");
		Execute("BEGIN");
		// The two insert statements are finalized on every path: sqlite3_close fails while a statement is left
		auto insertBill = PrepareStatement("INSERT INTO bills VALUES(?, ?, ?, ?, ?, ?, ?)");
		try
		{
			for (auto line: Split({ documents->GetDocument(0), documents->GetDocumentSize(0) }, '\n'))
			{
				auto fields = Split(line, '\t');
				if (fields.size() != 7)
				{
					continue;
				}
				std::string values[7];
				for (int i = 0; i < 7; ++i)
				{
					values[i] = std::string(fields[i]);
				}
				sqlite3_bind_text(insertBill, 1, values[0].c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(insertBill, 2, values[1].c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_int(insertBill, 3, std::atoi(values[2].c_str()));
				sqlite3_bind_text(insertBill, 4, values[3].c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_int(insertBill, 5, std::atoi(values[4].c_str()));
				sqlite3_bind_int(insertBill, 6, std::atoi(values[5].c_str()));
				sqlite3_bind_text(insertBill, 7, values[6].c_str(), -1, SQLITE_TRANSIENT);
				Step(insertBill);
				_names.push_back(values[0]);
				if (_types.empty() || _types.back() != values[1])
				{
					_types.push_back(values[1]);
				}
			}
		}
		catch (...)
		{
			sqlite3_finalize(insertBill);
			throw;
		}
		sqlite3_finalize(insertBill);
		auto insertParagraph = PrepareStatement("INSERT INTO book(paragraph) VALUES(?)");
		try
		{
			for (auto paragraph: Split({ documents->GetDocument(1), documents->GetDocumentSize(1) }, '\n'))
			{
				sqlite3_bind_text(insertParagraph, 1, paragraph.data(), static_cast<int>(paragraph.size()),
						SQLITE_TRANSIENT);
				Step(insertParagraph);
			}
		}
		catch (...)
		{
			sqlite3_finalize(insertParagraph);
			throw;
		}
		sqlite3_finalize(insertParagraph);
		Execute("COMMIT");
		if (_names.empty() || _types.empty())
		{
			throw ElpidaException("SqliteTask: no bills in the input");
		}

		_lookup = PrepareStatement("SELECT size, modified FROM bills WHERE name = ?");
		_range = PrepareStatement("SELECT name, size FROM bills WHERE type = ? AND number BETWEEN ? AND ? ORDER BY number");
		_aggregate = PrepareStatement("SELECT type, version, COUNT(*), AVG(size), MAX(size) FROM bills "
									  "GROUP BY type, version ORDER BY 3 DESC");
		_search = PrepareStatement("SELECT rowid, snippet(book, 0, '[', ']', '...', 12) FROM book WHERE book MATCH ? "
								   "ORDER BY rank LIMIT 10");
		_update = PrepareStatement("UPDATE bills SET size = size + 1 WHERE name = ?");
		_insert = PrepareStatement("INSERT INTO bills VALUES(?, 'tmp', ?, 'ih', 2, ?, '01-Jan-2027 00:00')");
		_delete = PrepareStatement("DELETE FROM bills WHERE type = 'tmp'");
	}

	SharedPtr<AbstractTaskData> SqliteTask::Finalize()
	{
		return std::move(_input);
	}

	Size SqliteTask::GetProcessedDataSize() const
	{
		return StatementsPerWorkload;
	}

	void SqliteTask::RunWorkload()
	{
		// What an application does with its database: key lookups, range queries, reports, searches and a write
		// transaction. The same pseudo-random choices every time
		_seed = 12345;
		for (int i = 0; i < 500; ++i)
		{
			sqlite3_bind_text(_lookup, 1, _names[Next() % _names.size()].c_str(), -1, SQLITE_STATIC);
			Step(_lookup);
		}
		for (int i = 0; i < 50; ++i)
		{
			const int first = static_cast<int>(Next() % 6000);
			sqlite3_bind_text(_range, 1, _types[Next() % _types.size()].c_str(), -1, SQLITE_STATIC);
			sqlite3_bind_int(_range, 2, first);
			sqlite3_bind_int(_range, 3, first + 100);
			Step(_range);
		}
		for (int i = 0; i < 5; ++i)
		{
			Step(_aggregate);
		}
		constexpr auto termCount = sizeof(SearchTerms) / sizeof(SearchTerms[0]);
		for (std::size_t i = 0; i < 50; ++i)
		{
			sqlite3_bind_text(_search, 1, SearchTerms[i % termCount], -1, SQLITE_STATIC);
			Step(_search);
		}

		Execute("BEGIN");
		for (int i = 0; i < 200; ++i)
		{
			sqlite3_bind_text(_update, 1, _names[Next() % _names.size()].c_str(), -1, SQLITE_STATIC);
			Step(_update);
		}
		char name[32];
		for (int i = 0; i < 200; ++i)
		{
			std::snprintf(name, sizeof(name), "TMP-%d", i);
			sqlite3_bind_text(_insert, 1, name, -1, SQLITE_TRANSIENT);
			sqlite3_bind_int(_insert, 2, i);
			sqlite3_bind_int(_insert, 3, 1000 + i);
			Step(_insert);
		}
		Step(_delete);
		Execute("COMMIT");
	}

	void SqliteTask::DoRunImpl(const CancellationToken& cancellationToken)
	{
		Exec([&]()
		{
			RunWorkload();
		});
	}

	TaskInfo SqliteTask::DoGetInfo() const
	{
		return {
				"SQLite",
				"Runs the queries and updates of an application on an SQLite database in memory",
				"Statements",
				"The rate of SQL statements",
				ResultType::Throughput
		};
	}

	Size SqliteTask::GetOperationsPerformedPerRun()
	{
		return 1;
	}

	UniquePtr<Task> SqliteTask::DoDuplicate() const
	{
		return std::make_unique<SqliteTask>();
	}
} // Elpida::Benchmarks::Database
