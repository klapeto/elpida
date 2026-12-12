// TEST-ONLY batch 2 candidates: SQLite (app database on real data) and QuickJS (real JS libraries on real input).
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/Optimization.hpp"

#include "sqlite/sqlite3.h"
#include "quickjs/quickjs.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace Elpida::Benchmarks::Candidates
{
	struct Workload
	{
		virtual ~Workload() = default;
		virtual void Iterate() = 0;
		virtual std::size_t Bytes() const = 0;
	};

	static std::string ReadText(const char* name)
	{
		const char* dir = std::getenv("ELPIDA_CAND_DIR");
		std::string path = std::string(dir ? dir : ".") + "/" + name;
		FILE* f = std::fopen(path.c_str(), "rb");
		if (!f) throw ElpidaException("cannot open ", path);
		std::string data;
		char buf[65536];
		std::size_t n;
		while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.append(buf, n);
		std::fclose(f);
		return data;
	}

	static std::vector<std::string> Split(const std::string& s, char sep)
	{
		std::vector<std::string> out;
		std::size_t a = 0, b;
		while ((b = s.find(sep, a)) != std::string::npos) { out.push_back(s.substr(a, b - a)); a = b + 1; }
		if (a < s.size()) out.push_back(s.substr(a));
		return out;
	}

	// An application database in memory: bills(name, type, number, version, session, size, modified) from the govinfo
	// listing of the 119th Congress (24,277 rows), book(paragraph) FTS5 over Pride and Prejudice (2,509 paragraphs).
	// One iteration = a fixed mix: 500 key lookups, 50 range queries, 5 aggregates, 50 full-text searches and a
	// write transaction (200 updates, 200 inserts, 200 deletes).
	struct Sqlite : Workload
	{
		sqlite3* db = nullptr;
		sqlite3_stmt *lookup, *range, *aggregate, *search, *update, *insert, *remove;
		std::vector<std::string> names, types, words;
		std::uint32_t seed = 12345;

		std::uint32_t Next() { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
		void Exec(const char* sql) { char* e = nullptr; if (sqlite3_exec(db, sql, nullptr, nullptr, &e) != SQLITE_OK) throw ElpidaException("sqlite: ", e ? e : sql); }
		sqlite3_stmt* Prepare(const char* sql) { sqlite3_stmt* s; if (sqlite3_prepare_v2(db, sql, -1, &s, nullptr) != SQLITE_OK) throw ElpidaException("sqlite: ", sqlite3_errmsg(db)); return s; }
		static void Drain(sqlite3_stmt* s) { int r; while ((r = sqlite3_step(s)) == SQLITE_ROW) { int v = sqlite3_column_int(s, 0); DoNotOptimize(v); } if (r != SQLITE_DONE) throw ElpidaException("sqlite step"); sqlite3_reset(s); }

		Sqlite()
		{
			if (sqlite3_open(":memory:", &db) != SQLITE_OK) throw ElpidaException("sqlite open");
			Exec("CREATE TABLE bills(name TEXT PRIMARY KEY, type TEXT, number INTEGER, version TEXT, session INTEGER, size INTEGER, modified TEXT);"
				 "CREATE INDEX bills_type_number ON bills(type, number);"
				 "CREATE VIRTUAL TABLE book USING fts5(paragraph);");
			Exec("BEGIN");
			auto ins = Prepare("INSERT INTO bills VALUES(?,?,?,?,?,?,?)");
			const int step = std::getenv("ELPIDA_CAND_DB_STEP") ? std::atoi(std::getenv("ELPIDA_CAND_DB_STEP")) : 1;	// test: keep every step-th row and paragraph
			int row = 0;
			for (auto& line : Split(ReadText("bills.tsv"), '\n'))
			{
				if (row++ % step != 0) continue;
				auto f = Split(line, '\t');
				if (f.size() != 7) continue;
				sqlite3_bind_text(ins, 1, f[0].c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_text(ins, 2, f[1].c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_int(ins, 3, std::atoi(f[2].c_str()));
				sqlite3_bind_text(ins, 4, f[3].c_str(), -1, SQLITE_TRANSIENT);
				sqlite3_bind_int(ins, 5, std::atoi(f[4].c_str()));
				sqlite3_bind_int(ins, 6, std::atoi(f[5].c_str()));
				sqlite3_bind_text(ins, 7, f[6].c_str(), -1, SQLITE_TRANSIENT);
				if (sqlite3_step(ins) != SQLITE_DONE) throw ElpidaException("sqlite insert");
				sqlite3_reset(ins);
				names.push_back(f[0]);
				if (types.empty() || types.back() != f[1]) types.push_back(f[1]);
			}
			sqlite3_finalize(ins);
			auto bk = Prepare("INSERT INTO book(paragraph) VALUES(?)");
			row = 0;
			for (auto& p : Split(ReadText("book.txt"), '\n'))
			{
				if (row++ % step != 0) continue;
				sqlite3_bind_text(bk, 1, p.c_str(), -1, SQLITE_TRANSIENT);
				if (sqlite3_step(bk) != SQLITE_DONE) throw ElpidaException("sqlite fts insert");
				sqlite3_reset(bk);
			}
			sqlite3_finalize(bk);
			Exec("COMMIT");
			words = { "pride", "prejudice", "Darcy", "Elizabeth", "Bingley", "Pemberley", "marriage", "letter", "sister",
					  "ball", "Wickham", "Lydia", "Collins", "Netherfield", "fortune", "dance", "officer", "Lady Catherine",
					  "Longbourn", "happiness", "\"good humour\"", "proud OR vain", "Jane NEAR Bingley", "aunt", "regiment" };
			lookup = Prepare("SELECT size, modified FROM bills WHERE name = ?");
			range = Prepare("SELECT name, size FROM bills WHERE type = ? AND number BETWEEN ? AND ? ORDER BY number");
			aggregate = Prepare("SELECT type, version, COUNT(*), AVG(size), MAX(size) FROM bills GROUP BY type, version ORDER BY 3 DESC");
			search = Prepare("SELECT rowid, snippet(book, 0, '[', ']', '...', 12) FROM book WHERE book MATCH ? ORDER BY rank LIMIT 10");
			update = Prepare("UPDATE bills SET size = size + 1 WHERE name = ?");
			insert = Prepare("INSERT INTO bills VALUES(?, 'tmp', ?, 'ih', 2, ?, '01-Jan-2027 00:00')");
			remove = Prepare("DELETE FROM bills WHERE type = 'tmp'");
		}
		~Sqlite() override
		{
			for (auto s : { lookup, range, aggregate, search, update, insert, remove }) sqlite3_finalize(s);
			sqlite3_close(db);
		}
		void Iterate() override
		{
			seed = 12345;
			for (int i = 0; i < 500; ++i) { sqlite3_bind_text(lookup, 1, names[Next() % names.size()].c_str(), -1, SQLITE_STATIC); Drain(lookup); }
			for (int i = 0; i < 50; ++i)
			{
				int a = (int)(Next() % 6000);
				sqlite3_bind_text(range, 1, types[Next() % types.size()].c_str(), -1, SQLITE_STATIC);
				sqlite3_bind_int(range, 2, a);
				sqlite3_bind_int(range, 3, a + 100);
				Drain(range);
			}
			for (int i = 0; i < 5; ++i) Drain(aggregate);
			for (int i = 0; i < 50; ++i) { sqlite3_bind_text(search, 1, words[i % words.size()].c_str(), -1, SQLITE_STATIC); Drain(search); }
			Exec("BEGIN");
			for (int i = 0; i < 200; ++i) { sqlite3_bind_text(update, 1, names[Next() % names.size()].c_str(), -1, SQLITE_STATIC); Drain(update); }
			char name[32];
			for (int i = 0; i < 200; ++i)
			{
				std::snprintf(name, sizeof name, "TMP-%d", i);
				sqlite3_bind_text(insert, 1, name, -1, SQLITE_TRANSIENT);
				sqlite3_bind_int(insert, 2, i);
				sqlite3_bind_int(insert, 3, 1000 + i);
				Drain(insert);
			}
			Drain(remove);
			Exec("COMMIT");
		}
		std::size_t Bytes() const override { return 1; }
	};

	// marked renders five Elpida docs (4-13 KB, 53 KB in all, NUL-separated in docs.md) to HTML one at a time, then acorn parses marked's own source (60 KB)
	struct QuickJs : Workload
	{
		JSRuntime* rt = JS_NewRuntime();
		JSContext* ctx = JS_NewContext(rt);
		JSValue work, md, src;
		void Eval(const std::string& code, const char* file)
		{
			JSValue v = JS_Eval(ctx, code.c_str(), code.size(), file, JS_EVAL_TYPE_GLOBAL);
			if (JS_IsException(v)) { JSValue e = JS_GetException(ctx); const char* s = JS_ToCString(ctx, e); std::string m = s ? s : "?"; JS_FreeCString(ctx, s); JS_FreeValue(ctx, e); throw ElpidaException("js: ", m); }
			JS_FreeValue(ctx, v);
		}
		QuickJs()
		{
			Eval(ReadText("marked.umd.js"), "marked.umd.js");
			Eval(ReadText("acorn.js"), "acorn.js");
			const char* part = std::getenv("ELPIDA_CAND_JS");	// test: "marked" or "acorn" alone
			std::string body = !part ? "let n = 0; for (const doc of md.split('\\0')) n += marked.parse(doc).length; return n + acorn.parse(src, { ecmaVersion: 'latest' }).body.length;"
				: std::string(part) == "marked" ? "let n = 0; for (const doc of md.split('\\0')) n += marked.parse(doc).length; return n;" : "return acorn.parse(src, { ecmaVersion: 'latest' }).body.length;";
			Eval("globalThis.work = function (md, src) { " + body + " };", "work.js");
			JSValue global = JS_GetGlobalObject(ctx);
			work = JS_GetPropertyStr(ctx, global, "work");
			JS_FreeValue(ctx, global);
			auto m = ReadText(std::getenv("ELPIDA_CAND_MD") ? std::getenv("ELPIDA_CAND_MD") : "docs.md"), s = ReadText("marked.umd.js");
			md = JS_NewStringLen(ctx, m.data(), m.size());
			src = JS_NewStringLen(ctx, s.data(), s.size());
		}
		~QuickJs() override
		{
			JS_FreeValue(ctx, work); JS_FreeValue(ctx, md); JS_FreeValue(ctx, src);
			JS_FreeContext(ctx); JS_FreeRuntime(rt);
		}
		void Iterate() override
		{
			JSValue args[2] = { md, src };
			JSValue r = JS_Call(ctx, work, JS_UNDEFINED, 2, args);
			if (JS_IsException(r)) { JS_FreeValue(ctx, JS_GetException(ctx)); throw ElpidaException("js work failed"); }
			JS_FreeValue(ctx, r);
		}
		std::size_t Bytes() const override { return 1; }
	};

	std::unique_ptr<Workload> MakeBatch2(int kind)
	{
		if (kind == 9) return std::make_unique<Sqlite>();
		return std::make_unique<QuickJs>();
	}
}
