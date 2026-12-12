// Compressed sizes of the zlib decompression inputs (GenerateLoremIpsum text, seed 12345, zlib level 9 as
// ZlibCompressionTask): the benchmark counts compressed bytes, summarize-size.py converts to plaintext bytes.
// The generator is copied from the test copy of GenerateLoremIpsum.cpp. Build: g++ -O1 -std=c++17 <this> -lz
#include <random>
#include <cstring>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <zlib.h>
	static const char* words[] = { "lorem", "ipsum", "dolor", "sit", "amet", "consectetur", "adipiscing", "elit",
								   "sed", "do", "eiusmod", "tempor", "incididunt", "ut", "labore", "et", "dolore",
								   "magna", "aliqua", "ut", "enim", "ad", "minim", "veniam", "quis", "nostrud",
								   "exercitation", "ullamco", "laboris", "nisi", "aliquip", "ex", "ea",
								   "commodo", "consequat", "duis", "aute", "irure", "in", "reprehenderit", "voluptate",
								   "velit","esse", "cillum", "eu", "fugiat", "nulla",
								   "pariatur", "excepteur", "sint", "occaecat", "cupidatat", "non", "proident",
								   "sunt", "culpa", "qui", "officia", "deserunt", "mollit", "anim", "id", "est","laborum",
								   "sed", "perspiciatis", "unde", "omnis", "iste", "natus", "error", "voluptatem",
								   "accusantium", "doloremque", "laudantium", "totam", "rem", "aperiam", "eaque","ipsa",
								   "quae", "ab", "illo", "inventore", "veritatis", "quasi", "architecto", "beatae",
								   "vitae", "dicta", "explicabo", "nemo", "ipsam", "quia",
								   "voluptas", "aspernatur", "aut", "odit", "fugit", "consequuntur",
								   "magni", "dolores", "eos", "ratione", "sequi", "nesciunt", "neque",
								   "porro", "quisquam", "dolorem", "adipisci", "numquam","eius", "modi",
								   "tempora", "incidunt", "magnam", "aliquam", "quaerat", "minima", "nostrum", "exercitationem",
								   "ullam", "corporis", "suscipit", "laboriosam", "nisi", "aliquid", "ex", "ea",
								   "commodi", "consequatur", "quis", "autem", "vel", "eum", "iure",
								   "quam", "nihil", "molestiae", "illum", "quo" };
static void TestLoremIpsum(unsigned char* data, std::size_t _size, unsigned seed)
	{
		const std::size_t initialWords = 19;
		const std::size_t sentenceMinWordCount = 5;
		const std::size_t sentenceMaxWordCount = 15;
		const std::size_t paragraphMinSentenceCount = 5;
		const std::size_t paragraphMaxSentenceCount = 10;

		auto generator = std::mt19937(seed); // NOLINT(*-msc51-cpp)

		std::size_t i = 0;
		std::size_t initialWordIndex = 0;
		while (i < _size && initialWordIndex < initialWords)
		{
			auto nextWord = words[initialWordIndex++];
			auto wordSize = std::strlen(nextWord);

			auto copySize = std::min(wordSize, _size - i);
			std::memcpy(data + i, nextWord, copySize);

			if (i == 0)
			{
				data[i] = 'L';
			}

			i += copySize;

			if (i < _size)
			{
				data[i++] = ' ';
			}
		}

		if (i > 0)
		{
			data[i - 1] = '.';
			if (i < _size)
			{
				data[i++] = ' ';
			}
		}

		auto nextSentence = [&]() -> std::size_t { return generator() % (sentenceMaxWordCount - sentenceMinWordCount + 1) + sentenceMinWordCount; };
		auto nextParagraph = [&]() -> std::size_t { return generator() % (paragraphMaxSentenceCount - paragraphMinSentenceCount + 1) + paragraphMinSentenceCount; };

		std::size_t sentenceCount = 1;
		std::size_t wordCount = 0;
		std::size_t nextSentenceWordCount = nextSentence();
		std::size_t nextParagraphSentenceCount = nextParagraph();

		for (; i < _size;)
		{
			auto nextWordIndex = generator() % (sizeof(words) / sizeof(words[0]));
			auto nextWord = words[nextWordIndex];

			auto wordSize = std::strlen(nextWord);

			auto copySize = std::min(wordSize, _size - i);
			std::memcpy(data + i, nextWord, copySize);

			i += copySize;

			if (wordCount == 0)
			{
				data[i - copySize] = std::toupper(data[i - copySize]);
			}

			if (i < _size)
			{
				data[i++] = ' ';
			}

			if (++wordCount >= nextSentenceWordCount)
			{
				wordCount = 0;
				nextSentenceWordCount = nextSentence();

				if (i > 0)
				{
					data[i - 1] = '.';
					if (i < _size)
					{
						data[i++] = ' ';
					}
				}

				if (++sentenceCount >= nextParagraphSentenceCount)
				{
					sentenceCount = 0;
					nextParagraphSentenceCount = nextParagraph();

					if (i < _size)
					{
						data[i++] = '\n';
						if (i < _size)
						{
							data[i++] = '\n';
						}
					}
				}
			}
		}
	}

int main(){ for (std::size_t kb : {8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768}) { std::size_t n=kb*1024; std::vector<unsigned char> d(n); TestLoremIpsum(d.data(), n, 12345);
 for (int lvl : {6,9}) { uLongf c=compressBound(n); std::vector<unsigned char> o(c); compress2(o.data(),&c,d.data(),n,lvl); printf("%zu %d %lu\n",kb,lvl,(unsigned long)c);} } }
