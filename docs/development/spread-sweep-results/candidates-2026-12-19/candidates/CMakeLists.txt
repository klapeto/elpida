# TEST-ONLY candidate benchmarks, round 3 (2026-12-19). Never in the repository; sources kept in the record
# docs/development/spread-sweep-results/candidates-2026-12-19.

include(../../../cmake-modules/EmbedAssets.cmake)

# MiniSat 2.2 (niklasso/minisat 37dc6c6): the core and simplifying solvers and the option registry. One change: the
# friend declaration of mkLit had a default argument, which current compilers reject; the default moved to its
# definition.
set(CAND3_MINISAT ${CMAKE_CURRENT_SOURCE_DIR}/libs/minisat)
add_library(cand3-minisat STATIC ${CAND3_MINISAT}/minisat/core/Solver.cc ${CAND3_MINISAT}/minisat/simp/SimpSolver.cc
        ${CAND3_MINISAT}/minisat/utils/Options.cc)
target_include_directories(cand3-minisat PUBLIC ${CAND3_MINISAT})
target_compile_definitions(cand3-minisat PUBLIC NDEBUG __STDC_LIMIT_MACROS __STDC_FORMAT_MACROS)
# MiniSat writes "%"PRIi64 without spaces, an error in C++11 unless downgraded
target_compile_options(cand3-minisat PUBLIC -Wno-reserved-user-defined-literal PRIVATE -w)
target_link_libraries(cand3-minisat PUBLIC zlibstatic musl-lite)

# The Spectrogram benchmark's input, as in the math plugin
set(CAND3_EMBEDDED_SOURCES)
elpida_embed_file(CAND3_EMBEDDED_SOURCES Elpida::Benchmarks::Candidates3
        "${CMAKE_CURRENT_SOURCE_DIR}/../Math/Assets/SpectrogramInput.s16" SpectrogramInput)

add_library(elpida-candidate3-benchmarks ${CAND3_EMBEDDED_SOURCES} Plugin.cpp Candidates3.cpp SparseSolver.cpp
        SatSolver.cpp ParallelSpectrogram.cpp ../Math/FFTCalculator.cpp)
target_include_directories(elpida-candidate3-benchmarks PRIVATE ../Math)
target_link_libraries(elpida-candidate3-benchmarks PUBLIC cand3-minisat elpida-core elpida-platform elpida-common-tasks
        elpida-math musl-lite)
