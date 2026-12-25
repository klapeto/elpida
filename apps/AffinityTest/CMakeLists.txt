project("Elpida Affinity Test" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Compares single-thread benchmarks pinned to one processor with OS scheduling"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

add_executable(elpida-affinity-test Main.cpp)

target_link_libraries(elpida-affinity-test PUBLIC elpida-core elpida-platform elpida-application elpida-shared)

# A development tool: built, but not installed, so the release packages don't ship it. To use it, copy it from the
# build directory next to elpida-cli: it uses the same info dumper and Benchmarks directory.
