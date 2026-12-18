project("Elpida games benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida games benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

add_library(elpida-games-benchmarks
        Plugin.cpp
        ChessSearchTask.cpp
        ChessSearchBenchmark.cpp
)

target_link_libraries(elpida-games-benchmarks PUBLIC elpida-core elpida-common-tasks stockfish musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-games-benchmarks ARCHIVE)
endif ()
