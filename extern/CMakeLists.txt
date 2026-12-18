if (ELPIDA_EXTERN_OVERRIDE)
    set(ELPIDA_EXTERN_PATH ${ELPIDA_EXTERN_OVERRIDE})
else ()
    set(ELPIDA_EXTERN_PATH ${CMAKE_CURRENT_SOURCE_DIR})
endif ()

set(ZLIB_BUILD_EXAMPLES OFF)
add_subdirectory(${ELPIDA_EXTERN_PATH}/zlib ${CMAKE_CURRENT_BINARY_DIR}/zlib)

set(ZLIB_INCLUDE_DIRECTORIES
        ${ELPIDA_EXTERN_PATH}/zlib
        ${CMAKE_CURRENT_BINARY_DIR}/zlib
)

set(ZLIB_INCLUDE_DIRECTORIES ${ZLIB_INCLUDE_DIRECTORIES} PARENT_SCOPE)

set(PNG_SHARED OFF)
set(PNG_TESTS OFF)
set(PNG_TOOLS OFF)
# SSE2/NEON/VSX/MSA filter code differs per target (docs/development/code-parity.md)
set(PNG_HARDWARE_OPTIMIZATIONS OFF CACHE BOOL "" FORCE)
set(ZLIB_USE_STATIC_LIBS ON)

if (UNIX)
    set(ZLIB_LIBRARY ${CMAKE_CURRENT_BINARY_DIR}/zlib/${CMAKE_STATIC_LIBRARY_PREFIX}z${CMAKE_STATIC_LIBRARY_SUFFIX} CACHE PATH "" FORCE)
else ()
    set(ZLIB_LIBRARY ${CMAKE_CURRENT_BINARY_DIR}/zlib/${CMAKE_STATIC_LIBRARY_PREFIX}zlibstatic${CMAKE_STATIC_LIBRARY_SUFFIX} CACHE PATH "" FORCE)
endif ()

set(ZLIB_INCLUDE_DIR ${ZLIB_INCLUDE_DIRECTORIES})
add_subdirectory(${ELPIDA_EXTERN_PATH}/libpng ${CMAKE_CURRENT_BINARY_DIR}/libpng)

set(LIBPNG_INCLUDE_DIRECTORIES
        ${ELPIDA_EXTERN_PATH}/libpng
        ${CMAKE_CURRENT_BINARY_DIR}/libpng
        PARENT_SCOPE
)

set(BOOST_REGEX_STANDALONE ON)
add_subdirectory(${ELPIDA_EXTERN_PATH}/boost-regex ${CMAKE_CURRENT_BINARY_DIR}/boost-regex)

if (WIN32)
    # Detours ships no CMake build, only the core sources are needed for hooking
    set(DETOURS_SOURCE_DIR ${ELPIDA_EXTERN_PATH}/detours/src)
    add_library(detours STATIC
            ${DETOURS_SOURCE_DIR}/detours.cpp
            ${DETOURS_SOURCE_DIR}/disasm.cpp
            ${DETOURS_SOURCE_DIR}/modules.cpp
    )
    target_include_directories(detours PUBLIC ${DETOURS_SOURCE_DIR})
    # -fms-extensions: MSVC integer suffixes (ui64). Detours redefines ERROR_DYNAMIC_CODE_BLOCKED from winerror.h
    target_compile_options(detours PRIVATE -fms-extensions -Wno-macro-redefined -Wno-ignored-attributes)
endif ()

# Libraries of the application benchmarks (docs/development/third-party-libraries.md). Built without their SIMD code
# and without runtime CPU detection, so every target runs the same C code.

# Copies a source file into the build directory, replacing each FIND text (which must be there) with its REPLACE text:
# for the few changes Windows XP and code parity need, so the submodules stay as upstream has them.
# elpida_copy_with_changes(<input> <output> [<find> <replace>]...)
function(elpida_copy_with_changes INPUT OUTPUT)
    file(READ "${INPUT}" CONTENT)
    # Each pair is read from ARGV<n>, not from the ARGN list, so texts may contain semicolons (C code)
    if (ARGC GREATER 2)
        math(EXPR LAST_FIND "${ARGC} - 2")
        foreach (FIND_INDEX RANGE 2 ${LAST_FIND} 2)
            math(EXPR REPLACE_INDEX "${FIND_INDEX} + 1")
            set(FIND "${ARGV${FIND_INDEX}}")
            string(FIND "${CONTENT}" "${FIND}" POSITION)
            if (POSITION EQUAL -1)
                message(FATAL_ERROR "${INPUT} changed: \"${FIND}\" was not found")
            endif ()
            string(REPLACE "${FIND}" "${ARGV${REPLACE_INDEX}}" CONTENT "${CONTENT}")
        endforeach ()
    endif ()
    # configure_file only rewrites the copy when it changed, so it is not rebuilt at every configure
    file(WRITE "${OUTPUT}.tmp" "${CONTENT}")
    configure_file("${OUTPUT}.tmp" "${OUTPUT}" COPYONLY)
    file(REMOVE "${OUTPUT}.tmp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${INPUT}")
endfunction()

# stb_image (JPEG decoding): header only, the implementation is compiled in src/Benchmarks/Image/StbImage.c
add_library(stb-image INTERFACE)
target_include_directories(stb-image INTERFACE ${ELPIDA_EXTERN_PATH}/stb)

# dr_flac (FLAC decoding): header only, the implementation is compiled in src/Benchmarks/Audio/DrFlac.c. Its leading-zero
# count (the bit reader, for most samples) is made the same source on every target: its aarch64 code (a zero check and
# __builtin_clzll, or __builtin_clzl with the 32-bit cache), which compiles to CLZ on ARM and BSR on x86. Upstream uses
# CLZ on ARM, but on x86 only LZCNT after a cpuid check, which DR_FLAC_NO_SIMD leaves out, so x86 got its C table
# instead (13% slower on the 10900K: docs/development/spread-sweep-results/flac-clz-10900k-2026-12-15).
elpida_copy_with_changes(${ELPIDA_EXTERN_PATH}/dr-libs/dr_flac.h ${CMAKE_CURRENT_BINARY_DIR}/dr-libs/dr_flac.h
        "static DRFLAC_INLINE drflac_uint32 drflac__clz(drflac_cache_t x)\n{\n"
        "static DRFLAC_INLINE drflac_uint32 drflac__clz(drflac_cache_t x)\n{\n    /* Elpida: the same code on every target (extern/CMakeLists.txt) */\n    if (x == 0) {\n        return sizeof(x)*8;\n    }\n#ifdef DRFLAC_64BIT\n    return (drflac_uint32)__builtin_clzll((drflac_uint64)x);\n#else\n    return (drflac_uint32)__builtin_clzl((drflac_uint32)x);\n#endif\n\n")
add_library(dr-flac INTERFACE)
target_include_directories(dr-flac INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/dr-libs)

# Box2D (physics simulation): its scalar code path; the SSE2/AVX2/NEON paths are chosen per target and AVX2 by cpuid.
# Windows XP: the semaphore of its thread scheduler (not used with one worker) is created with CreateSemaphoreW instead
# of the Vista CreateSemaphoreExW, with the same rights.
set(BOX2D_SOURCE_DIR ${ELPIDA_EXTERN_PATH}/box2d/src)
file(GLOB BOX2D_SOURCES ${BOX2D_SOURCE_DIR}/*.c)
list(REMOVE_ITEM BOX2D_SOURCES ${BOX2D_SOURCE_DIR}/timer.c)
elpida_copy_with_changes(${BOX2D_SOURCE_DIR}/timer.c ${CMAKE_CURRENT_BINARY_DIR}/box2d/timer.c
        "CreateSemaphoreExW( NULL, initCount, INT_MAX, NULL, 0, SEMAPHORE_ALL_ACCESS )"
        "CreateSemaphoreW( NULL, initCount, INT_MAX, NULL )")
add_library(box2d STATIC ${BOX2D_SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/box2d/timer.c)
target_include_directories(box2d PUBLIC ${ELPIDA_EXTERN_PATH}/box2d/include PRIVATE ${BOX2D_SOURCE_DIR})
target_compile_definitions(box2d PUBLIC BOX2D_DISABLE_SIMD)
set_target_properties(box2d PROPERTIES C_STANDARD 17)

# SQLite (database): the amalgamation, single-threaded, with full-text search. SQLITE_OMIT_RANDOMNESS: its random
# numbers start from a fixed seed instead of the OS's entropy, the same on every target. Windows XP: that leaves its
# entropy gathering as the only caller of GetTickCount64 (Vista), so its system call table gets no GetTickCount64.
elpida_copy_with_changes(${ELPIDA_EXTERN_PATH}/sqlite/sqlite3.c ${CMAKE_CURRENT_BINARY_DIR}/sqlite/sqlite3.c
        "{ \"GetTickCount64\",          (SYSCALL)GetTickCount64,          0 },"
        "{ \"GetTickCount64\",          (SYSCALL)0,                       0 },")
add_library(sqlite STATIC ${CMAKE_CURRENT_BINARY_DIR}/sqlite/sqlite3.c)
target_include_directories(sqlite PUBLIC ${ELPIDA_EXTERN_PATH}/sqlite)
target_compile_definitions(sqlite PRIVATE SQLITE_THREADSAFE=0 SQLITE_OMIT_LOAD_EXTENSION SQLITE_ENABLE_FTS5
        SQLITE_DEFAULT_MEMSTATUS=0 SQLITE_DQS=0 SQLITE_OMIT_DEPRECATED SQLITE_TEMP_STORE=3 SQLITE_OMIT_RANDOMNESS)

# QuickJS-ng (JavaScript): the engine without quickjs-libc. Windows XP: its thread helpers (cutils.h) use
# InitOnceExecuteOnce and condition variables, which XP does not have, and only the Atomics object uses them. So on
# every target the Atomics object is left out (CONFIG_ATOMICS) and the helpers are not compiled (JS_HAVE_THREADS 0).
# The .c files are compiled from copies next to the changed cutils.h, so that they all include it.
set(QUICKJS_SOURCE_DIR ${ELPIDA_EXTERN_PATH}/quickjs-ng)
set(QUICKJS_COPY_DIR ${CMAKE_CURRENT_BINARY_DIR}/quickjs-ng)
elpida_copy_with_changes(${QUICKJS_SOURCE_DIR}/cutils.h ${QUICKJS_COPY_DIR}/cutils.h
        "#if defined(EMSCRIPTEN) || defined(__wasi__) || defined(__DJGPP)\n\n#define JS_HAVE_THREADS 0"
        "#if 1 /* Elpida: no threads on any target (extern/CMakeLists.txt) */\n\n#define JS_HAVE_THREADS 0")
elpida_copy_with_changes(${QUICKJS_SOURCE_DIR}/quickjs.c ${QUICKJS_COPY_DIR}/quickjs.c
        "#include \"quickjs-c-atomics.h\"\n#define CONFIG_ATOMICS\n"
        "/* Elpida: CONFIG_ATOMICS left out (extern/CMakeLists.txt) */\n")
foreach (QUICKJS_FILE dtoa.c libregexp.c libunicode.c)
    elpida_copy_with_changes(${QUICKJS_SOURCE_DIR}/${QUICKJS_FILE} ${QUICKJS_COPY_DIR}/${QUICKJS_FILE})
endforeach ()
add_library(quickjs-ng STATIC
        ${QUICKJS_COPY_DIR}/quickjs.c
        ${QUICKJS_COPY_DIR}/dtoa.c
        ${QUICKJS_COPY_DIR}/libregexp.c
        ${QUICKJS_COPY_DIR}/libunicode.c
)
target_include_directories(quickjs-ng PUBLIC ${QUICKJS_SOURCE_DIR})
target_compile_definitions(quickjs-ng PRIVATE _GNU_SOURCE)

# Stockfish 11 (chess search): the last release with only the classical evaluation (no neural network file). No
# POPCNT/PEXT (USE_POPCNT, USE_PEXT): its software popcount and magic multiplies, as its Makefile's general builds.
# IS_64BIT on every target: one source for the magic bitboard index (a 64-bit multiply), which the 32-bit targets
# (i386, armv7) compile to 32-bit multiplies, instead of upstream's 32-bit variant there (other magics, two multiplies).
# Its main.cpp (the UCI loop) is left out. Windows: its processor group code finds the Windows 7 APIs with
# GetProcAddress, so it loads on XP.
set(STOCKFISH_SOURCE_DIR ${ELPIDA_EXTERN_PATH}/stockfish/src)
file(GLOB STOCKFISH_SOURCES ${STOCKFISH_SOURCE_DIR}/*.cpp)
list(REMOVE_ITEM STOCKFISH_SOURCES ${STOCKFISH_SOURCE_DIR}/main.cpp)
add_library(stockfish STATIC ${STOCKFISH_SOURCES} ${STOCKFISH_SOURCE_DIR}/syzygy/tbprobe.cpp)
target_include_directories(stockfish PUBLIC ${STOCKFISH_SOURCE_DIR})
target_compile_definitions(stockfish PUBLIC IS_64BIT PRIVATE NDEBUG)
# C++11 as its Makefile (later standards make its clamp() ambiguous with std::clamp)
set_target_properties(stockfish PROPERTIES CXX_STANDARD 11)
find_package(Threads REQUIRED)
target_link_libraries(stockfish PUBLIC Threads::Threads)
if (WIN32)
    # Its Windows calls pass narrow strings (GetModuleHandle("Kernel32.dll"), CreateFile), so not the wide API that
    # Elpida's UNICODE selects
    target_compile_options(stockfish PRIVATE -UUNICODE -U_UNICODE)
endif ()

include(../cmake-modules/openssl.cmake)
#include(../cmake-modules/hwloc.cmake)
