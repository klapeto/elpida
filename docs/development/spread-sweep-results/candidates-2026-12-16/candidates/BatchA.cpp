// TEST-ONLY batch A: zstd and xz decompression of real files, a chess engine search, text shaping.
#include "Workload.hpp"

#include "Elpida/Core/Optimization.hpp"

#include <zstd.h>
#include <lzma.h>
#include <hb.h>

#include "bitboard.h"
#include "position.h"
#include "search.h"
#include "thread.h"
#include "tt.h"
#include "uci.h"
#include "endgame.h"

#include <cstring>
#include <deque>
#include <iostream>
#include <sstream>
#include <streambuf>

namespace PSQT
{
	void init();
}
std::vector<std::string> setup_bench(const Position&, std::istream&);

namespace Elpida::Benchmarks::Candidates2
{
	// zstd: decompress files.tar.zst (the 1.25 MB tar of real files of the zlib decompression input, zstd -19) with a
	// reused context, as an application decompressing archives or packages. Amount = decompressed bytes.
	struct ZstdDecompress : Workload
	{
		std::vector<unsigned char> in = ReadInput("files.tar.zst");
		std::vector<unsigned char> out;
		ZSTD_DCtx* ctx = ZSTD_createDCtx();
		ZstdDecompress()
		{
			const auto size = ZSTD_getFrameContentSize(in.data(), in.size());
			if (size == ZSTD_CONTENTSIZE_UNKNOWN || size == ZSTD_CONTENTSIZE_ERROR) throw ElpidaException("zstd size");
			out.resize(size);
		}
		~ZstdDecompress() override { ZSTD_freeDCtx(ctx); }
		void Iterate() override
		{
			const auto n = ZSTD_decompressDCtx(ctx, out.data(), out.size(), in.data(), in.size());
			if (ZSTD_isError(n) || n != out.size()) throw ElpidaException("zstd decompress");
			auto* p = out.data();
			DoNotOptimize(p);
		}
		std::size_t Amount() const override { return out.size(); }
	};

	// xz: decompress files.tar.xz (xz -6, CRC64 check) with liblzma's single-call decoder, as xz/package managers.
	// Amount = decompressed bytes.
	struct XzDecompress : Workload
	{
		std::vector<unsigned char> in = ReadInput("files.tar.xz");
		std::vector<unsigned char> out = std::vector<unsigned char>(ReadInput("files.tar").size());
		void Iterate() override
		{
			uint64_t memlimit = UINT64_MAX;
			size_t inPos = 0, outPos = 0;
			const auto r = lzma_stream_buffer_decode(&memlimit, 0, nullptr, in.data(), &inPos, in.size(), out.data(),
				&outPos, out.size());
			if (r != LZMA_OK || outPos != out.size()) throw ElpidaException("xz decompress");
			auto* p = out.data();
			DoNotOptimize(p);
		}
		std::size_t Amount() const override { return out.size(); }
	};

	// Chess: Stockfish 11 (classical evaluation) searches its bench positions (from real games; Chess960 ones left out)
	// to a fixed depth, one search thread, a cleared hash table of CAND_SF_HASH MB (default 4) per iteration.
	// Amount = positions searched.
	struct NullBuffer : std::streambuf
	{
		int overflow(int c) override { return c; }
	};

	struct ChessSearch : Workload
	{
		std::vector<std::string> positions;	// "fen [moves ...]"
		int depth = (int)EnvInt("CAND_SF_DEPTH", 10);
		bool threadsUp = false;
		NullBuffer null;
		ChessSearch()
		{
			static bool initialized = false;
			if (!initialized)
			{
				UCI::init(Options);
				PSQT::init();
				Bitboards::init();
				Position::init();
				Bitbases::init();
				Endgames::init();
				initialized = true;
			}
			Position pos;
			StateInfo st;
			pos.set("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", false, &st, nullptr);
			std::istringstream args("16 1 1 default depth");
			bool chess960 = false;
			for (const auto& cmd : setup_bench(pos, args))
			{
				if (cmd.find("UCI_Chess960 value true") != std::string::npos) chess960 = true;
				if (cmd.find("UCI_Chess960 value false") != std::string::npos) chess960 = false;
				if (!chess960 && cmd.rfind("position fen ", 0) == 0) positions.push_back(cmd.substr(13));
			}
			const long count = EnvInt("CAND_SF_POSITIONS", (long)positions.size());
			if (count < (long)positions.size()) positions.resize(count);
		}
		void Iterate() override
		{
			auto* old = std::cout.rdbuf(&null);
			if (!threadsUp)
			{
				// Created here, on the measured (pinned) thread, so the search thread inherits its affinity
				// (the hash resize waits for the main search thread, so the thread first)
				Threads.set(1);
				Options["Hash"] = std::to_string(EnvInt("CAND_SF_HASH", 4));
				threadsUp = true;
			}
			Search::clear();
			for (const auto& p : positions)
			{
				std::istringstream is(p);
				std::string fen, token;
				while (is >> token && token != "moves") fen += token + " ";
				StateListPtr states(new std::deque<StateInfo>(1));
				Position pos;
				pos.set(fen, false, &states->back(), Threads.main());
				while (is >> token)
				{
					const Move m = UCI::to_move(pos, token);
					if (m == MOVE_NONE) break;
					states->emplace_back();
					pos.do_move(m, states->back());
				}
				Search::LimitsType limits;
				limits.depth = depth;
				limits.startTime = now();
				Threads.start_thinking(pos, states, limits, false);
				Threads.main()->wait_for_search_finished();
			}
			std::cout.rdbuf(old);
		}
		std::size_t Amount() const override { return positions.size(); }
	};

	// Text shaping: HarfBuzz shapes the paragraphs of the Wikipedia article "Earth" in English, Greek, Russian,
	// Vietnamese (Noto Sans), Arabic (Noto Sans Arabic) and Hindi (Noto Sans Devanagari), about 16 KB each, at 16 px,
	// and breaks them into lines of 600 px at spaces, as a browser or text view lays out a page. Amount = UTF-8 bytes.
	struct TextShaping : Workload
	{
		struct Paragraph
		{
			int font;
			std::string language, text;
		};
		std::vector<Paragraph> paragraphs;
		std::vector<std::vector<unsigned char>> fontData;
		std::vector<hb_font_t*> fonts;
		hb_buffer_t* buffer = hb_buffer_create();
		std::size_t bytes = 0;
		long lines = 0;
		TextShaping()
		{
			for (const char* name : { "NotoSans-Regular.ttf", "NotoSansArabic-Regular.ttf", "NotoSansDevanagari-Regular.ttf" })
			{
				fontData.push_back(ReadInput(name));
				auto& d = fontData.back();
				hb_blob_t* blob = hb_blob_create((const char*)d.data(), (unsigned)d.size(), HB_MEMORY_MODE_READONLY, nullptr, nullptr);
				hb_face_t* face = hb_face_create(blob, 0);
				hb_font_t* font = hb_font_create(face);
				hb_font_set_scale(font, 16 * 64, 16 * 64);
				fonts.push_back(font);
				hb_face_destroy(face);
				hb_blob_destroy(blob);
			}
			const auto text = ReadInput("text.tsv");
			std::string s(text.begin(), text.end());
			std::istringstream is(s);
			std::string line;
			while (std::getline(is, line))
			{
				const auto t1 = line.find('\t'), t2 = line.find('\t', t1 + 1);
				paragraphs.push_back({ std::stoi(line.substr(0, t1)), line.substr(t1 + 1, t2 - t1 - 1), line.substr(t2 + 1) });
				bytes += paragraphs.back().text.size();
			}
		}
		~TextShaping() override
		{
			for (auto* f : fonts) hb_font_destroy(f);
			hb_buffer_destroy(buffer);
		}
		void Iterate() override
		{
			const hb_position_t lineWidth = 600 * 64;
			long count = 0;
			for (const auto& p : paragraphs)
			{
				hb_buffer_clear_contents(buffer);
				hb_buffer_add_utf8(buffer, p.text.data(), (int)p.text.size(), 0, (int)p.text.size());
				hb_buffer_set_language(buffer, hb_language_from_string(p.language.data(), (int)p.language.size()));
				hb_buffer_guess_segment_properties(buffer);
				hb_shape(fonts[p.font], buffer, nullptr, 0);
				unsigned n;
				const hb_glyph_info_t* info = hb_buffer_get_glyph_infos(buffer, &n);
				const hb_glyph_position_t* pos = hb_buffer_get_glyph_positions(buffer, &n);
				// Greedy line breaking at spaces (in visual order; good enough for a layout cost)
				hb_position_t width = 0, sinceBreak = 0;
				for (unsigned i = 0; i < n; ++i)
				{
					width += pos[i].x_advance;
					sinceBreak += pos[i].x_advance;
					if (p.text[info[i].cluster] == ' ') sinceBreak = 0;
					if (width > lineWidth)
					{
						++count;
						width = sinceBreak;
					}
				}
				++count;
			}
			lines = count;
			DoNotOptimize(lines);
		}
		std::size_t Amount() const override { return bytes; }
	};

	std::unique_ptr<Workload> MakeZstdDecompress() { return std::make_unique<ZstdDecompress>(); }
	std::unique_ptr<Workload> MakeXzDecompress() { return std::make_unique<XzDecompress>(); }
	std::unique_ptr<Workload> MakeChessSearch() { return std::make_unique<ChessSearch>(); }
	std::unique_ptr<Workload> MakeTextShaping() { return std::make_unique<TextShaping>(); }
}
