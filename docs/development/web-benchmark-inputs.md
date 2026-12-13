# Real-world inputs for the Json, XML and Regex benchmarks

Until 2026-11-19 the three benchmarks processed 2048 bytes of generated input: the Json and XML documents were one short
element repeated (`JsonGenerationTask`, `XmlGenerationTask`), and the Regex text was generated lorem ipsum. After a few
elements the branch predictor knows the whole input, so the parsers ran far more predictably than on any real document.
They now process real documents, embedded at build time like the SVG and Compilation inputs (`EmbedFile.cmake`, and
`EmbedFileSet.cmake` for a set of documents) and copied into the task data by `EmbeddedDocumentTask` or
`EmbeddedDocumentSetTask`. Sources and licenses: `src/Benchmarks/Web/Assets/README.md`.

| Benchmark | Input | Size |
|---|---|---|
| Json Parsing | 64 random Wikidata items (CC0), one per iteration in turn, since 2026-12-12 (before: entity Q2034599) | 1.6-56 KB, 1,073,167 B in all |
| XML Parsing | 64 random bills of the 119th U.S. Congress (public domain), one per iteration in turn, since 2026-12-12 (before: H.R. 2225) | 2.2-57 KB, 753,216 B in all |
| Regex (Boost) | *Pride and Prejudice*, chapters 1-3 (public domain), UTF-8 punctuation | 11,726 B |

The benchmarks no longer have a size configuration. The Regex benchmark still writes its match target over the last
bytes of the text (`RegexTask`), so the whole text is searched.

## Document sets (2026-12-12)

One document parsed over and over is learned by large branch predictors: on the i7-1065G7 (Ice Lake) the 8 KB bill
mispredicted 0.28 times per 1000 instructions, against 4.4 on real content, so the benchmark measured how much of its
input a core can memorize rather than how it parses. Real content of natural sizes removes that without being tuned to
any CPU. XML and Json now go through 64 documents each, sampled at random from real sources (bills: all bill files of
the 119th Congress up to 64 KB, 95.6% of them, median 8.2 KB like all bills; Wikidata: random item ids, up to 64 KB),
one document per iteration in the order of the set's `documents.txt`:

- `EmbedFileSet.cmake` embeds a set as one array with an offset table; `EmbeddedDocumentSetTask` copies it into a
  `DocumentSetTaskData` (a copy per thread in the multi-thread run, as before; a set is not split).
- `ParseXmlDocumentSetTask` (new; `ParseXmlTask`, which the SVG benchmarks use, is unchanged) and `ParseJsonTask`
  (now set-only) take a `DocumentSetTaskData`, throw on any other input, and parse the next document each iteration,
  still releasing the previous tree first. The bytes per iteration are the mean document size
  (`GetAverageDocumentSize`, rounded down: 11,769 B XML, 16,768 B Json).
- The 64 KB cap keeps each parse tree (6-8x the document) in cache; the documents themselves are read once per parse
  and prefetched, which costs little even from DRAM.

**Zlib decompression** changed with them: instead of 16 KB of generated lorem ipsum compressed in setup, it decompresses
an embedded zlib stream of real files (`src/Benchmarks/Compression/Assets/`: a 1.25 MB tar of the whole of *Pride and
Prejudice*, 16 of the bills and 16 of the items, level 6, 365 KB). It has no size configuration any more; its result is
still in compressed bytes per second.

Measured on five machines before the change with a test build
([input-pool-2026-12-12](spread-sweep-results/input-pool-2026-12-12/README.md#real-content-2026-12-12-1743-1745)):
real content against the single input, relative to the i9-10900K, moves the single-thread score by +2.6% (i3-330M),
+1.5% (Pi 4), +1.4% (TR 1920X) and -3.8% (i7-1065G7, whose zlib decompression had run at 1.44x the 10900K on memorized
input and runs at 0.80x on real content). DRAM reads stay negligible on x86 (no cycles stall on an L3 miss); the Pi
reads more past its L2, its speed moves by -2.6% to +1.2%. Regex over the whole book was within 4% of the excerpt, so
Regex keeps the excerpt. The base scores of the three benchmarks are measured again (provisional until a reference
session; measured in the reference session of 2026-12-13, [reference-runs/2026-12-13](reference-runs/2026-12-13/README.md)).

## Keeping the footprint in cache

Full-run benchmarks must depend as little as possible on memory performance (DRAM speed must not shape the score), on
small CPUs too. Staying in the caches is not a requirement in itself (clarified 2026-12-12): data that is streamed once
and prefetched costs little even from DRAM (1024 different documents cycled: at most 1.3% on x86, 4% on a Pi 4,
[input-pool-2026-12-12](spread-sweep-results/input-pool-2026-12-12/README.md#1024-document-pools-dram-use-and-effect-2026-12-12-1724-1726)),
while a structure used at random, like a parse tree, has to stay in cache (a spilled XML tree: 11-31%). For the trees
the budget that matters is the cache per core under the multi-thread run, where every thread parses its own copy:
256 KB on a Raspberry Pi 4 (1 MB L2 for 4 cores), 128 KB on quad-core Cortex-A53 devices (512 KB L2).

**Exception: C++ Compilation** (decided 2026-12-11). Clang's own code and state do not fit these caches whatever the
compiled source: on the Pi 4 it reaches memory about 10 times per 1000 instructions single-thread, on the i3-330M about
1.8, with smaller inputs too, so it scales only about 2.3-2.6x on the Pi's 4 cores. It is kept as it is, as the one
full-run benchmark with a large code footprint; its multi-thread scaling on CPUs with a small shared cache is expected.
See [compilation-benchmark.md](compilation-benchmark.md#cache-footprint-2026-12-11).

The measurements below were taken with the single documents used until 2026-12-12.

The parsed result is several times the input: about 5.5x for the nlohmann Json tree and 6-8x for `XmlElement`. Both
parse tasks assigned the new result over the previous one, so two trees were alive during each parse. They now release
the previous result first (`ParseJsonTask`, `ParseXmlTask`): the same work per iteration (one release, one parse), half
the peak.

Peak live heap per parse (host build with a counting `operator new`, input included):

| Input | Before (two trees) | Now (release first) |
|---|---|---|
| Json, 9.8 KB | 123 KB | 66 KB |
| XML, 12 KB (first candidate, H.R. 3383) | 160 KB | 86 KB |
| XML, 8 KB (H.R. 2225) | 132 KB | 70 KB |

Simulated last-level cache misses per 1000 instructions of the parse task (callgrind, D1 32 KB 8-way, one last-level
cache of the given size, 16-way; the simulation is independent of the machine running it):

| Benchmark | Old input | Real input, two trees | Real input, release first (final) |
|---|---|---|---|
| Json, LL 128 KB | 0.024 | 0.456 | 0.037 |
| Json, LL 256 KB | 0.012 | 0.031 | 0.013 |
| XML, LL 128 KB | 0.010 | 0.668 (12 KB) | 0.133 |
| XML, LL 256 KB | 0.007 | 0.045 (12 KB) | 0.031 |
| Regex, LL 64 KB | 0.002 | 0.003 | 0.003 |

Json fits 128 KB per core like the old input. XML fits 256 KB but not quite 128 KB: the misses scale with the run
length (0.139 in a 1 s run, 0.127 in a 3 s run), so they happen on every parse, and shrinking the document from 12 to
8 KB barely changed them. Most are write misses in `memcpy`/`memmove` (string copies) and in the growth of the children
vectors. On a quad-core Cortex-A53 under the multi-thread run this is estimated at 1-2% of the XML result; see Open.

## Measurements on the i9-10900K

Ubuntu 26.04, performance governor, turbo on. `old` = the 2048-byte generated inputs, `new` = real inputs (12 KB XML),
`final` = real inputs (8 KB XML) and release-first. Interleaved rounds, single thread on CPU 2 (8 rounds) and 10 threads
on CPUs 0-9 (5 rounds), whole process under `perf stat`. Base64 Encode, which did not change, is the control.

Single thread, median and spread ((max - min) / median); events per 1000 instructions:

| Benchmark | Build | Result | Spread | Branch mispredicts | L1 misses | L2 misses | L3 misses |
|---|---|---|---|---|---|---|---|
| XML | old | 194.4 Mchars/s | 3.8% | 0.265 | 1.61 | 0.0080 | 0.00015 |
| XML | final | 100.9 Mchars/s | 3.0% | 1.453 | 0.88 | 0.0458 | 0.00013 |
| Json | old | 108.7 Mchars/s | 2.3% | 0.975 | 1.97 | 0.0202 | 0.00014 |
| Json | final | 144.4 Mchars/s | 2.1% | 1.321 | 1.70 | 0.0247 | 0.00015 |
| Regex | old | 103.3 Mchars/s | 2.0% | 2.377 | 0.014 | 0.0014 | 0.00014 |
| Regex | final | 168.3 Mchars/s | 2.7% | 2.900 | 0.030 | 0.0016 | 0.00017 |
| Base64 Encode (control) | old / final | 2199 / 2202 MB/s | 1.4% / 2.2% | 0.053 / 0.062 | 0.006 | 0.0007 | 0.00010 |

- **The inputs are less predictable, as intended.** XML mispredicts 5.5 times as often per instruction, Json 1.35
  times, Regex 1.2 times. The repeated XML element had made the XML parser almost branch-free in practice.
- **Nothing reaches DRAM.** L3 misses per 1000 instructions are the same for every build and the same as the control,
  single-thread and with 10 threads (0.00008 to 0.00010).
- **Release-first works.** Json's L2 misses go from 0.117 (real input, two trees) back to 0.025, the old input's level;
  XML's halve (0.099 to 0.046) and stay in the 10900K's L3. It costs nothing: Json `new` and `final` both 144 Mchars/s.
- **The results change**, so the base scores of these three benchmarks must be measured again
  ([reference-run.md](reference-run.md)): XML -48%, Json +33%, Regex +63% in characters per second. Results from
  before and after are not comparable.
- **Spread is unchanged** (2-4% single-thread for old and final alike).

Multi-thread scaling (10 threads / 1 thread): XML 8.70x old, 8.80x final; Json 8.64x, 8.42x; Regex 8.50x, 8.47x;
control 8.41x, 8.49x. The real inputs scale like the control, so there is no memory limit on this machine.

## Measurements on the i3-330M

Westmere (2010), 2 cores with Hyper-Threading, 256 KB L2 per core, 3 MB L3 shared; Ubuntu 18.04 (kernel 5.4),
performance governor. Same builds and method as on the 10900K: single thread on CPU 2 (8 rounds), 2 threads on separate
cores (CPUs 0 and 2) and 4 threads (both siblings of both cores, so two threads share each L2), 5 rounds each. The
counters are multiplexed on this CPU (each counts about 80% of the time): good for comparing builds, not exact. Events
per 1000 instructions; "LLC" is `longest_lat_cache.miss`, a last-level miss that goes to memory.

| Benchmark | Build | 1 thread | Spread | Mispredicts | L2 misses | LLC misses | LLC misses, 4 threads |
|---|---|---|---|---|---|---|---|
| XML | old | 53.95 Mchars/s | 4.9% | 2.50 | 0.143 | 0.0038 | 0.0026 |
| XML | final | 27.93 Mchars/s | 4.6% | 3.04 | 0.317 | 0.0065 | 0.0164 |
| Json | old | 25.02 Mchars/s | 3.0% | 5.01 | 0.186 | 0.0054 | 0.0073 |
| Json | final | 34.39 Mchars/s | 3.7% | 5.71 | 0.227 | 0.0059 | 0.0120 |
| Regex | old | 23.77 Mchars/s | 6.7% | 7.40 | 0.044 | 0.0058 | 0.0051 |
| Regex | final | 43.52 Mchars/s | 5.3% | 7.00 | 0.048 | 0.0051 | 0.0044 |
| Base64 Encode (control) | final | 666 MB/s | 6.3% | 0.11 | 0.015 | 0.0020 | 0.0023 |

- **Memory traffic stays negligible.** Single-thread, the final inputs miss the last-level cache as rarely as the old
  ones (0.005-0.0065 per 1000 instructions, near the control). With 4 threads sharing two L2s, XML reaches 0.0164: at
  about 200 cycles each, roughly 3 cycles per 1000 instructions, well under 1% of the run time.
- **Release-first helps more here.** From `new` to `final`, 4-thread L2 misses drop from 1.26 to 0.89 (XML) and from
  1.16 to 0.59 (Json).
- **Scaling** (2 cores / 1 thread; 4 threads / 1 thread): XML 2.05x/2.16x old, 1.91x/2.07x final; Json 1.95x/2.36x,
  1.94x/2.33x; Regex 1.96x/2.34x, 2.03x/2.32x; control 1.93x/1.71x. XML's 2-core scaling is 7% lower with the final
  input, inside the 4-6% single-thread spread these short runs have on this machine; the 10900K shows no such loss.
- **The old inputs favoured the newer CPU's branch predictor.** Mispredicts rise only 1.1-1.2x here (XML 2.50 to 3.04)
  against 5.5x for XML on the 10900K: the 10900K had learned the repeated element, the 330M much less. How much faster
  the 10900K is (single thread) changes accordingly: XML 3.60x old, 3.61x final; Json 4.34x, 4.20x; Regex 4.35x, 3.87x
  (control 3.31x). The real inputs narrow the gap where the repetition had helped the new core.

## Measurements on the Raspberry Pi 4

Cortex-A72 at 1.8 GHz, 1 MB L2 shared by the 4 cores and no L3, so an L2 miss goes to memory; Ubuntu 24.04
(kernel 6.8), performance governor. The Pi also serves DNS and DHCP (Pi-hole, about 0.6% of one core). Same builds
(aarch64) and method: single thread on CPU 2 (8 rounds), 3 threads on CPUs 1-3 (leaving CPU 0 to Pi-hole) and 4 threads
(5 rounds each). Before each run the runner waits until the SoC is at 68 C or below, and it records the temperature, the
throttle flags and the lowest ARM clock during the run: the maximum was 78.3 C, the clock never left 1.8 GHz and no
throttling happened during the runs. "DRAM" is `l2d_cache_refill` per 1000 instructions.

| Benchmark | Build | 1 thread | DRAM, 1 thread | DRAM, 4 threads | Scaling, 4 threads |
|---|---|---|---|---|---|
| XML | old | 46.51 Mchars/s | 0.0064 | 0.0074 | 3.94x |
| XML | new (two trees, 12 KB) | 26.64 Mchars/s | 0.0163 | 0.5263 | 3.58x |
| XML | final | 25.04 Mchars/s | 0.0106 | 0.1377 | 3.86x |
| Json | old | 20.84 Mchars/s | 0.0088 | 0.0201 | 3.97x |
| Json | new (two trees) | 29.07 Mchars/s | 0.0174 | 0.2464 | 3.74x |
| Json | final | 29.31 Mchars/s | 0.0105 | 0.0431 | 3.91x |
| Regex | old | 25.65 Mchars/s | 0.0047 | 0.0029 | 3.97x |
| Regex | final | 39.24 Mchars/s | 0.0064 | 0.0038 | 3.97x |
| Base64 Encode (control) | final | 641 MB/s | 0.0029 | 0.0016 | 3.97x |

- **This is the machine where the footprint matters.** With all four cores parsing, the real inputs with two live trees
  reached memory 70 (XML) and 12 (Json) times as often as the old inputs, and scaling fell from 3.94x to 3.58x (XML) and
  3.97x to 3.74x (Json): DRAM speed was affecting the multi-thread score.
- **Release-first fixes most of it.** The final builds scale 3.86x (XML) and 3.91x (Json) against 3.97x for the
  control: XML loses about 2% and Json about 1.5% to memory in the 4-thread run. Single-thread and 3-thread are close to
  the control (3 threads: XML 2.98x, Json 2.98x, control 2.99x).
- **Regex is layout-sensitive on the A72.** The `new` and `final` builds run identical regex code on identical text, yet
  `final` is 9% slower with 70% more mispredicts (8.5 against 5.0 per 1000 instructions), in every round: the code
  around it moved (different XML and Json code), and the A72's branch predictor aliases differently. The same pair
  differs by 1% on the 10900K and 4% on the 330M. This is the code-placement effect of
  [run-to-run-spread.md](run-to-run-spread.md), not an effect of the input, but it means an unrelated change can move
  the Regex result on this core by several percent.

## XML parser: text nodes without `std::ostringstream` (2026-11-20)

`XmlParser` built every text and CDATA node through a `std::ostringstream` and copied the result out with `str()`. It
now appends to a `std::string` and moves it into the element. The parse tree is identical (checked node by node,
attributes and content, on the XML input, the SVG benchmark document, the old generated input and the 12 KB bill), so
the SVG benchmarks, which use the same parser, are unaffected in their output. Builds: `old` (2048-byte generated
input), `before` (real input, release-first, previous parser), `after` (with the parser change). XML and the Base64
control, interleaved rounds as above.

| Machine | old | before | after | after / before |
|---|---|---|---|---|
| i9-10900K, 1 thread | 194.0 Mchars/s | 101.7 | 180.0 | 1.77x |
| i3-330M, 1 thread | 55.1 Mchars/s | 28.4 | 50.9 | 1.79x |
| Raspberry Pi 4, 1 thread | 46.6 Mchars/s | 25.1 | 45.5 | 1.81x |

Multi-thread scaling (threads / 1 thread), XML old / before / after, and the control:

| Machine | XML old | XML before | XML after | Control |
|---|---|---|---|---|
| i9-10900K, 10 cores | 8.73x | 8.77x | 8.84x | 8.64x |
| i3-330M, 2 cores | 2.02x | 2.00x | 2.00x | 2.00x |
| i3-330M, 4 threads | 2.15x | 2.18x | 2.31x | 1.77x |
| Raspberry Pi 4, 3 cores | 2.97x | 2.98x | 3.00x | 2.99x |
| Raspberry Pi 4, 4 cores | 3.91x | 3.90x | 3.85x | 3.97x |

- **The parser is about 1.8 times as fast on every machine**, so the XML result changes again (base scores are measured
  after this change).
- **Memory traffic per parse falls to about a third** on the Pi with 4 cores: 0.069 memory refills per 1000
  instructions after, against 0.111 before, with roughly half the instructions per character.
- **On the Pi's 4-core run, XML stays 1.5-3% below the control**, as the old input does (3.91x); the 4-core runs
  spread 3-4%, so the remaining difference is at the edge of what these runs can resolve. The Pi stayed at 1.8 GHz
  (maximum 77.4 C).
- In the callgrind simulation, misses at a 128 KB cache halve (0.133 to 0.072 per 1000 instructions) and at 256 KB fall
  to 0.016 (old input 0.007).

## XML parser: text nodes through a fixed buffer (2026-11-20)

Text and CDATA characters now go into a 256-byte `StringBuffer` (`include/Elpida/Xml/StringBuffer.hpp`), which appends
to the `std::string` in blocks, instead of `std::string::append` per character. The parse trees are identical (XML
input, three SVGs, and a synthetic file with text and CDATA nodes longer than the buffer and of exactly 256/257
characters). The longest text node of the XML input is 244 characters, so in the benchmark the buffer is copied out once
per node; the gain is the per-character capacity checks that go away. Builds: `before` (previous commit, the
`std::string` parser), `after` (with `StringBuffer`); same tree otherwise, Release, 10 interleaved rounds, XML and the
Base64 encode control, performance governor.

| Machine | before | after | after / before | Control |
|---|---|---|---|---|
| i9-10900K, 1 thread | 187.5 Mchars/s | 305.3 | 1.63x (rounds 1.60-1.65) | 1.00 |
| i9-10900K, 10 cores | | | 1.63x (1.61-1.65) | 1.00 |
| i3-330M, 1 thread | 51.1 Mchars/s | 73.2 | 1.43x (1.43-1.45) | 1.00 |
| i3-330M, 4 threads | | | 1.52x (1.51-1.56) | 1.00 |
| Raspberry Pi 4, 1 thread | 45.6 Mchars/s | 67.1 | 1.47x (1.44-1.49) | 1.00 |
| Raspberry Pi 4, 4 cores | | | 1.47x (1.33-1.52), throttled | 1.01 |

Multi-thread scaling (threads / 1 thread), XML before / after, and the control:

| Machine | XML before | XML after | Control |
|---|---|---|---|
| i9-10900K, 10 cores | 8.45x | 8.47x | 8.30-8.34x |
| i3-330M, 4 threads | 2.29x | 2.43x | 1.75-1.76x |
| Raspberry Pi 4, 4 cores | 3.40x | 3.39x | 3.23-3.27x (throttled) |

- **Instructions per character fall to about 60%** on all three machines (0.60 10900K, 0.60 330M, 0.62 Pi). The gain
  differs by CPU because mispredicts per character stay the same on the 330M and the Pi (they become a larger share of
  the time: IPC 1.77 to 1.53 and 1.66 to 1.52), while on the 10900K they halve (IPC 2.63 to 2.58).
- **Multi-thread scaling is unchanged or better**, so the faster parser adds no cache or memory pressure. On the 330M
  Hyper-Threading has more to overlap (2.29x to 2.43x).
- **The Pi's 4-core runs were all thermally throttled** (83-86 C, clock down to 600 MHz in about a third of the runs,
  start temperature 75-77 C because the 60 s cooldown did not reach 68 C). Old and new were throttled alike, so the
  ratio matches the 1-thread one, but the 4-core scaling and its 13-22% spread are not meaningful.
- The 10900K `before` here is 187.5 Mchars/s against 180.0 for the same parser in the previous section: another build,
  so a different code layout (see "Run-to-run spread" in parity-checks.md).
- Together with the previous change, XML is about 2.6-2.9 times as fast as with the `ostringstream` parser. Base scores
  are measured after both changes.

## Open

- **Small shared caches.** After the `std::string` parser change, XML on the Pi 4 with 4 cores is 1.5-3% below the
  control, within the run spread, like the old input; Json about 1.5%. Not re-measured unthrottled after the
  `StringBuffer` change. Quad-core A53 devices (128 KB of L2 per core) not measured.
- **Regex code placement on the A72** (9% between two builds with identical regex code). Not investigated.
