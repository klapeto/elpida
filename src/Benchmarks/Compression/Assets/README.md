# Compression benchmark inputs

`ZlibDecompressionInput.zz` is the input of the Zlib decompression benchmark, embedded (see `EmbedFile.cmake`) so every
platform decompresses the same bytes: a ustar archive of real files (1,249,280 bytes) compressed with zlib at level 6,
gzip's default (zlib format, 364,915 bytes). The benchmark only decompresses it.

Do not edit it: any change changes the benchmark results. It is reproduced byte for byte by
`docs/development/spread-sweep-results/input-pool-2026-12-12/inputs/real/make-zlib-archive.py`.

| Archive member | Source | License |
|---|---|---|
| `pg1342.txt` | Jane Austen, *Pride and Prejudice* (1813), Project Gutenberg eBook #1342, plain text as distributed (772,386 bytes) | Public domain in the USA; distributed under the Project Gutenberg License contained in the file |
| `bills/*.xml` | 16 bills of the 119th United States Congress, the first 16 of `src/Benchmarks/Web/Assets/XmlDocuments/documents.txt` | Public domain (works of the U.S. Government, 17 U.S.C. 105) |
| `wikidata/*.json` | 16 Wikidata items, the first 16 of `src/Benchmarks/Web/Assets/JsonDocuments/documents.txt` | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |

Members have mtime 0, mode 644 and owner/group `elpida`.
