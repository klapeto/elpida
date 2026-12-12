# SQLite

`sqlite3.c` and `sqlite3.h` from the SQLite 3.55.0 amalgamation (public domain), unchanged:
`sqlite-amalgamation-3550000.zip` from <https://sqlite.org/download.html>, sha256
`c3408626159420e3096ff78825648787eb92e3e1250ecbae1ea096cfeb1fd782`.

SQLite publishes no git repository of the amalgamation, so the two files are kept here instead of a submodule. Build
options are in `extern/CMakeLists.txt` (target `sqlite`); the benchmark is in `src/Benchmarks/Database`.
