project("Elpida scripting benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida scripting benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

include(../../../cmake-modules/EmbedAssets.cmake)

# The scripts and documents of the JavaScript benchmark (sources and licenses in Assets/README.md)
set(SCRIPTING_BENCHMARK_EMBEDDED_SOURCES)
elpida_embed_file_set(SCRIPTING_BENCHMARK_EMBEDDED_SOURCES Elpida::Benchmarks::Scripting "${CMAKE_CURRENT_SOURCE_DIR}/Assets/JavaScriptDocuments" JavaScriptDocuments)

add_library(elpida-scripting-benchmarks
        ${SCRIPTING_BENCHMARK_EMBEDDED_SOURCES}
        Plugin.cpp
        RunJavaScriptTask.cpp
        JavaScriptBenchmark.cpp
)

target_link_libraries(elpida-scripting-benchmarks PUBLIC elpida-core elpida-common-tasks quickjs-ng musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-scripting-benchmarks ARCHIVE)
endif ()
