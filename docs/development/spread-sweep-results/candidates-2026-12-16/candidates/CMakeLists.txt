# TEST-ONLY candidate benchmarks, round 2 (2026-12-16). Never in the repository; sources kept in the record
# docs/development/spread-sweep-results/candidates-2026-12-16.

set(CAND_LIBS ${CMAKE_CURRENT_SOURCE_DIR}/libs)

# zstd 1.5.7 decompression: no assembly, no runtime BMI2 dispatch, no SSE2/NEON intrinsics (plain C on every target)
file(GLOB CAND_ZSTD_SOURCES ${CAND_LIBS}/zstd/lib/common/*.c ${CAND_LIBS}/zstd/lib/decompress/*.c)
add_library(cand-zstd STATIC ${CAND_ZSTD_SOURCES})
target_include_directories(cand-zstd PUBLIC ${CAND_LIBS}/zstd/lib)
target_compile_definitions(cand-zstd PRIVATE ZSTD_DISABLE_ASM DYNAMIC_BMI2=0 ZSTD_NO_INTRINSICS)
target_link_libraries(cand-zstd PUBLIC musl-lite)

# liblzma 5.8.1 (xz): decoders only, no threads, no CLMUL/ARM CRC (table CRC), generic C range decoder
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
set(XZ_THREADS no)
set(XZ_NLS OFF)
set(XZ_DOC OFF)
set(XZ_SANDBOX no)
set(XZ_CLMUL_CRC OFF)
set(XZ_ARM64_CRC32 OFF)
set(XZ_LOONGARCH_CRC32 OFF)
set(XZ_ENCODERS "")
set(XZ_MICROLZMA_ENCODER OFF)
set(XZ_TOOL_XZDEC OFF)
set(XZ_TOOL_LZMADEC OFF)
set(XZ_TOOL_LZMAINFO OFF)
set(XZ_TOOL_XZ OFF)
set(XZ_TOOL_SCRIPTS OFF)
set(XZ_TOOL_SYMLINKS OFF)
set(XZ_TOOL_SYMLINKS_LZMA OFF)
add_subdirectory(${CAND_LIBS}/xz ${CMAKE_CURRENT_BINARY_DIR}/xz EXCLUDE_FROM_ALL)
target_compile_definitions(liblzma PRIVATE LZMA_RANGE_DECODER_CONFIG=0)
# musl-lite comes after liblzma on the plugin's link line (liblzma's install export cannot name it)

# Stockfish 11 (classical evaluation): no POPCNT/PEXT (software popcount on every target), as its Makefile's general
# builds, with IS_64BIT on 64-bit targets
file(GLOB CAND_SF_SOURCES ${CAND_LIBS}/stockfish/src/*.cpp ${CAND_LIBS}/stockfish/src/syzygy/tbprobe.cpp)
list(REMOVE_ITEM CAND_SF_SOURCES ${CAND_LIBS}/stockfish/src/main.cpp)
add_library(cand-stockfish STATIC ${CAND_SF_SOURCES})
target_include_directories(cand-stockfish PUBLIC ${CAND_LIBS}/stockfish/src)
target_compile_definitions(cand-stockfish PUBLIC NDEBUG)
if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(cand-stockfish PUBLIC IS_64BIT)
endif ()
target_compile_options(cand-stockfish PRIVATE -w)
set_target_properties(cand-stockfish PROPERTIES CXX_STANDARD 11)  # its Makefile: -std=c++11 (own clamp)
find_package(Threads REQUIRED)
target_link_libraries(cand-stockfish PUBLIC Threads::Threads musl-lite)

# HarfBuzz 11.2.1: the amalgamation, built-in OpenType functions only, no threads
add_library(cand-harfbuzz STATIC ${CAND_LIBS}/harfbuzz/src/harfbuzz.cc)
target_include_directories(cand-harfbuzz PUBLIC ${CAND_LIBS}/harfbuzz/src)
target_compile_definitions(cand-harfbuzz PUBLIC HB_NO_MT)
target_compile_options(cand-harfbuzz PRIVATE -w)
target_link_libraries(cand-harfbuzz PUBLIC musl-lite)

# openh264 2.6.0 decoder: no X86_ASM/HAVE_NEON (plain C++ on every target, no CPU detection)
set(CAND_H264 ${CAND_LIBS}/openh264/codec)
file(GLOB CAND_H264_SOURCES ${CAND_H264}/common/src/*.cpp ${CAND_H264}/decoder/core/src/*.cpp ${CAND_H264}/decoder/plus/src/*.cpp)
add_library(cand-openh264 STATIC ${CAND_H264_SOURCES})
target_include_directories(cand-openh264 PUBLIC ${CAND_H264}/api/wels PRIVATE ${CAND_H264}/common/inc ${CAND_H264}/decoder/core/inc ${CAND_H264}/decoder/plus/inc)
target_compile_options(cand-openh264 PRIVATE -w)
target_link_libraries(cand-openh264 PUBLIC Threads::Threads musl-lite)

# x264 (stable, 0.165): --disable-asm config (no MMX/NEON), 8 bit, 4:2:0, posix threads, no THP madvise
if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CAND_X264_CONFIG ${CAND_LIBS}/x264-config/x86_64)
else ()
    set(CAND_X264_CONFIG ${CAND_LIBS}/x264-config/i386)
endif ()
set(CAND_X264 ${CAND_LIBS}/x264)
set(CAND_X264_SOURCES_X common/mc.c common/predict.c common/pixel.c common/macroblock.c common/frame.c common/dct.c
        common/cabac.c common/common.c common/rectangle.c common/set.c common/quant.c common/deblock.c common/vlc.c
        common/mvpred.c common/bitstream.c encoder/analyse.c encoder/me.c encoder/ratecontrol.c encoder/set.c
        encoder/macroblock.c encoder/cabac.c encoder/cavlc.c encoder/encoder.c encoder/lookahead.c common/threadpool.c)
list(TRANSFORM CAND_X264_SOURCES_X PREPEND ${CAND_X264}/)
set_source_files_properties(${CAND_X264_SOURCES_X} PROPERTIES COMPILE_DEFINITIONS "HIGH_BIT_DEPTH=0;BIT_DEPTH=8")
add_library(cand-x264 STATIC ${CAND_X264}/common/osdep.c ${CAND_X264}/common/base.c ${CAND_X264}/common/cpu.c
        ${CAND_X264}/common/tables.c ${CAND_X264}/encoder/api.c ${CAND_X264_SOURCES_X})
target_include_directories(cand-x264 PUBLIC ${CAND_X264} ${CAND_X264_CONFIG})
target_compile_definitions(cand-x264 PRIVATE _GNU_SOURCE)
target_compile_options(cand-x264 PRIVATE -w -ffast-math -std=gnu99)
target_link_libraries(cand-x264 PUBLIC Threads::Threads musl-lite)

# Opus 1.5.2 encoder: float, no intrinsics or runtime CPU detection (no OPUS_X86_*/OPUS_ARM_* macros), no DNN features
include(${CAND_LIBS}/opus/elpida-sources.cmake)
list(TRANSFORM CAND_OPUS_FILES PREPEND ${CAND_LIBS}/opus/)
add_library(cand-opus STATIC ${CAND_OPUS_FILES})
target_include_directories(cand-opus PUBLIC ${CAND_LIBS}/opus/include PRIVATE ${CAND_LIBS}/opus ${CAND_LIBS}/opus/celt
        ${CAND_LIBS}/opus/silk ${CAND_LIBS}/opus/silk/float)
target_compile_definitions(cand-opus PRIVATE OPUS_BUILD USE_ALLOCA HAVE_LRINTF HAVE_LRINT)
target_compile_options(cand-opus PRIVATE -w)
target_link_libraries(cand-opus PUBLIC musl-lite)

# libwebp 1.5.0 encoder: HAVE_CONFIG_H with no WEBP_HAVE_* (no SSE2/SSE4.1/NEON), no threads
file(GLOB CAND_WEBP_SOURCES ${CAND_LIBS}/libwebp/src/enc/*.c ${CAND_LIBS}/libwebp/src/dsp/*.c
        ${CAND_LIBS}/libwebp/src/utils/*.c ${CAND_LIBS}/libwebp/sharpyuv/*.c)
add_library(cand-webp STATIC ${CAND_WEBP_SOURCES})
target_include_directories(cand-webp PUBLIC ${CAND_LIBS}/libwebp/src ${CAND_LIBS}/libwebp)
target_compile_definitions(cand-webp PRIVATE HAVE_CONFIG_H)
target_compile_options(cand-webp PRIVATE -w)
target_link_libraries(cand-webp PUBLIC musl-lite)

# MobileNetV2 (ONNX model zoo mobilenetv2-12, float) as plain C generated by onnx2c 1154edb
add_library(cand-mobilenet STATIC ${CAND_LIBS}/mobilenet/mobilenetv2.c ${CAND_LIBS}/mobilenet/mobilenetv2-160.c
        ${CAND_LIBS}/mobilenet/mobilenetv2-112.c)
target_compile_options(cand-mobilenet PRIVATE -w)
target_link_libraries(cand-mobilenet PUBLIC musl-lite)

add_library(elpida-candidate2-benchmarks Plugin.cpp Candidates2.cpp BatchA.cpp BatchB.cpp BatchBDecode.cpp BatchC.cpp BatchD.cpp)
target_include_directories(elpida-candidate2-benchmarks PRIVATE ${CAND_LIBS}/xz/src/liblzma/api)
target_compile_definitions(elpida-candidate2-benchmarks PRIVATE LZMA_API_STATIC)
target_link_libraries(elpida-candidate2-benchmarks PUBLIC cand-zstd liblzma cand-stockfish cand-harfbuzz
        cand-openh264 cand-x264 cand-opus cand-webp cand-mobilenet
        elpida-core elpida-common-tasks musl-lite)
