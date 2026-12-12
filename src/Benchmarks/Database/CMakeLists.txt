project("Elpida database benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida database benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

include(../../../cmake-modules/EmbedAssets.cmake)

# The data of the SQLite benchmark (sources and licenses in Assets/README.md)
set(DATABASE_BENCHMARK_EMBEDDED_SOURCES)
elpida_embed_file_set(DATABASE_BENCHMARK_EMBEDDED_SOURCES Elpida::Benchmarks::Database "${CMAKE_CURRENT_SOURCE_DIR}/Assets/SqliteDocuments" SqliteDocuments)

add_library(elpida-database-benchmarks
        ${DATABASE_BENCHMARK_EMBEDDED_SOURCES}
        Plugin.cpp
        SqliteTask.cpp
        SqliteBenchmark.cpp
)

target_link_libraries(elpida-database-benchmarks PUBLIC elpida-core elpida-common-tasks sqlite musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-database-benchmarks ARCHIVE)
endif ()
