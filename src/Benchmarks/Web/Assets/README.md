# Web benchmark inputs

Real-world documents embedded into the Json Parsing, XML Parsing and Regex benchmarks (see `EmbedFile.cmake` and
`EmbedFileSet.cmake`), so every platform parses or searches the same bytes. The parsers go through each set one
document per iteration, in the order of its `documents.txt`, so the content varies as it does in real use (see
`docs/development/web-benchmark-inputs.md`).

Do not edit these files: they are byte-exact copies (or, for the text, a plain excerpt) of the sources below. Any change
changes the benchmark results.

| Files | Source | License |
|---|---|---|
| `XmlDocuments/` | 64 bills of the 119th United States Congress (753,216 bytes, 2.2-57 KB each, median 8.2 KB), sampled at random (seed 20261212) from the 24,280 bill files of all types and versions on govinfo up to 64 KB (95.6% of them). Each is `https://www.govinfo.gov/bulkdata/BILLS/119/<session>/<type>/<file name>` as downloaded on 2026-12-12 | Public domain (works of the U.S. Government, 17 U.S.C. 105; stated in each file's `dc:rights`) |
| `JsonDocuments/` | 64 Wikidata items (1,073,167 bytes, 1.6-56 KB each, median 12.6 KB) with seeded random ids (seed 20261212, Q1-Q135000000) up to 64 KB, fetched on 2026-12-12 with `wbgetentities` and written compactly in the `Special:EntityData` form (`{"entities":{"<id>":{...}}}`, non-ASCII as `\u` escapes). Each file holds its revision (`lastrevid`) | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) (Wikidata structured data) |
| `RegexBenchmarkText.txt` | Jane Austen, *Pride and Prejudice* (1813), the first 11.7 KB (chapter 1 to part of chapter 3), from Project Gutenberg eBook #1342; illustration captions and the Project Gutenberg header and license removed | Public domain |

The sampling and fetch scripts are in `docs/development/spread-sweep-results/input-pool-2026-12-12/inputs/real/`.
