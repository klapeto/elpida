project("Elpida audio benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida audio benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

include(../../../cmake-modules/EmbedAssets.cmake)

# The input of the FLAC decoding benchmark (source and license in Assets/README.md)
set(AUDIO_BENCHMARK_EMBEDDED_SOURCES)
elpida_embed_file(AUDIO_BENCHMARK_EMBEDDED_SOURCES Elpida::Benchmarks::Audio "${CMAKE_CURRENT_SOURCE_DIR}/Assets/FlacDecodingInput.flac" FlacDecodingInput)

add_library(elpida-audio-benchmarks
        ${AUDIO_BENCHMARK_EMBEDDED_SOURCES}
        Plugin.cpp
        DrFlac.c
        DecodeFlacTask.cpp
        FlacDecodingBenchmark.cpp
)

target_link_libraries(elpida-audio-benchmarks PUBLIC elpida-core elpida-common-tasks dr-flac musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-audio-benchmarks ARCHIVE)
endif ()
