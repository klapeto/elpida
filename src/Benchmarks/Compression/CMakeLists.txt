project("Elpida Compression benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida Compression benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

# The input of the Zlib decompression benchmark: real files compressed once, embedded so every platform decompresses the
# same bytes (sources and licenses in Assets/README.md)
set(ZLIB_DECOMPRESSION_INPUT "${CMAKE_CURRENT_SOURCE_DIR}/Assets/ZlibDecompressionInput.zz")
set(ZLIB_DECOMPRESSION_INPUT_CPP "${CMAKE_CURRENT_BINARY_DIR}/ZlibDecompressionInput.cpp")
add_custom_command(
        OUTPUT "${ZLIB_DECOMPRESSION_INPUT_CPP}"
        COMMAND ${CMAKE_COMMAND}
        -DINPUT=${ZLIB_DECOMPRESSION_INPUT}
        -DOUTPUT=${ZLIB_DECOMPRESSION_INPUT_CPP}
        -DNAMESPACE=Elpida::Benchmarks::Compression
        -DNAME=ZlibDecompressionInput
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../../../cmake-modules/EmbedFile.cmake"
        DEPENDS "${ZLIB_DECOMPRESSION_INPUT}" "${CMAKE_CURRENT_SOURCE_DIR}/../../../cmake-modules/EmbedFile.cmake"
        COMMENT "Embedding ZlibDecompressionInput.zz"
        VERBATIM)

add_library(elpida-compression-benchmarks
        "${ZLIB_DECOMPRESSION_INPUT_CPP}"
        Plugin.cpp
        ZlibCompressionTask.cpp
        ZlibCompressionBenchmark.cpp
        ZlibDecompressionTask.cpp
        ZlibDecompressionBenchmark.cpp
        ParallelZlibCompressionTask.cpp
        ParallelZlibCompressionBenchmark.cpp
)

target_include_directories(elpida-compression-benchmarks PRIVATE
        ${ZLIB_INCLUDE_DIRECTORIES}
)

target_link_libraries(elpida-compression-benchmarks PUBLIC elpida-core elpida-common-tasks zlibstatic musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-compression-benchmarks ARCHIVE)
endif ()