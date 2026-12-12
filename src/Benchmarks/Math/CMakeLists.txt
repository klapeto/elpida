project("Elpida math benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida math benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

include(../../../cmake-modules/EmbedAssets.cmake)

# The inputs of the Spectrogram and Route finding benchmarks (sources and licenses in Assets/README.md)
set(MATH_BENCHMARK_EMBEDDED_SOURCES)
elpida_embed_file(MATH_BENCHMARK_EMBEDDED_SOURCES Elpida::Benchmarks::Math "${CMAKE_CURRENT_SOURCE_DIR}/Assets/SpectrogramInput.s16" SpectrogramInput)
elpida_embed_file(MATH_BENCHMARK_EMBEDDED_SOURCES Elpida::Benchmarks::Math "${CMAKE_CURRENT_SOURCE_DIR}/Assets/RoadNetwork.txt" RoadNetwork)

add_library(elpida-math-benchmarks
        ${MATH_BENCHMARK_EMBEDDED_SOURCES}
        Plugin.cpp
        SpectrogramTask.cpp
        SpectrogramBenchmark.cpp
        PhysicsSimulationTask.cpp
        PhysicsSimulationBenchmark.cpp
        RouteFindingTask.cpp
        RouteFindingBenchmark.cpp
        FFTCalculator.cpp
        CalculateFFTInPlaceTask.cpp
        CalculateFFTInPlaceBenchmark.cpp
        DynamicMatrixMultiplicationTask.cpp
        DynamicMatrixMultiplicationBenchmark.cpp
        MatrixMultiplication32Task.cpp
        MatrixMultiplication32Benchmark.cpp
        MatrixInverse4Task.cpp
        MatrixInverse4Benchmark.cpp
        Body.cpp
        NBodySystem.cpp
        NBodyBenchmark.cpp
        NBodyTask.cpp
)

# no -ffast-math: it lets each target reassociate and vectorize differently (docs/development/code-parity.md)
target_link_libraries(elpida-math-benchmarks PUBLIC elpida-core elpida-platform elpida-common-tasks elpida-math box2d musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-math-benchmarks ARCHIVE)
endif ()