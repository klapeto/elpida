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
# for the few changes Windows XP needs, so the submodules stay as upstream has them.
# elpida_copy_with_changes(<input> <output> [<find> <replace>]...)
function(elpida_copy_with_changes INPUT OUTPUT)
    file(READ "${INPUT}" CONTENT)
    set(CHANGES ${ARGN})
    list(LENGTH CHANGES CHANGE_ITEMS)
    while (CHANGE_ITEMS GREATER 0)
        list(POP_FRONT CHANGES FIND REPLACE)
        string(FIND "${CONTENT}" "${FIND}" POSITION)
        if (POSITION EQUAL -1)
            message(FATAL_ERROR "${INPUT} changed: \"${FIND}\" was not found")
        endif ()
        string(REPLACE "${FIND}" "${REPLACE}" CONTENT "${CONTENT}")
        list(LENGTH CHANGES CHANGE_ITEMS)
    endwhile ()
    # configure_file only rewrites the copy when it changed, so it is not rebuilt at every configure
    file(WRITE "${OUTPUT}.tmp" "${CONTENT}")
    configure_file("${OUTPUT}.tmp" "${OUTPUT}" COPYONLY)
    file(REMOVE "${OUTPUT}.tmp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${INPUT}")
endfunction()

# stb_image (JPEG decoding): header only, the implementation is compiled in src/Benchmarks/Image/StbImage.c
add_library(stb-image INTERFACE)
target_include_directories(stb-image INTERFACE ${ELPIDA_EXTERN_PATH}/stb)

# dr_flac (FLAC decoding): header only, the implementation is compiled in src/Benchmarks/Audio/DrFlac.c
add_library(dr-flac INTERFACE)
target_include_directories(dr-flac INTERFACE ${ELPIDA_EXTERN_PATH}/dr-libs)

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

include(../cmake-modules/openssl.cmake)
#include(../cmake-modules/hwloc.cmake)
