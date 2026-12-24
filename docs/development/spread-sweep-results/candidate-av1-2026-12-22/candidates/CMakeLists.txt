# TEST-ONLY candidate benchmarks, round 4 (2026-12-22): AV1 decoding with dav1d. Never in the repository; sources kept
# in the record docs/development/spread-sweep-results/candidate-av1-2026-12-22.

# dav1d 1.5.5 (6c7bee6), unchanged: its C sources only (no assembly), 8-bit only, single-threaded; config.h hand-written
# (gen/dav1d_config/config.h) with no ARCH_* set, so every target compiles the same C code.
set(CAND4_DAV1D ${CMAKE_CURRENT_SOURCE_DIR}/libs/dav1d)
set(CAND4_DAV1D_SRC cdf.c cpu.c ctx.c data.c decode.c dequant_tables.c getbits.c intra_edge.c itx_1d.c lf_mask.c lib.c
        log.c mem.c msac.c obu.c pal.c picture.c qm.c ref.c refmvs.c scan.c tables.c thread_task.c warpmv.c wedge.c)
set(CAND4_DAV1D_TMPL cdef_apply_tmpl.c cdef_tmpl.c fg_apply_tmpl.c filmgrain_tmpl.c ipred_prepare_tmpl.c ipred_tmpl.c
        itx_tmpl.c lf_apply_tmpl.c loopfilter_tmpl.c looprestoration_tmpl.c lr_apply_tmpl.c mc_tmpl.c recon_tmpl.c)
list(TRANSFORM CAND4_DAV1D_SRC PREPEND ${CAND4_DAV1D}/src/)
list(TRANSFORM CAND4_DAV1D_TMPL PREPEND ${CAND4_DAV1D}/src/)
add_library(cand4-dav1d-8 OBJECT ${CAND4_DAV1D_TMPL})
add_library(cand4-dav1d STATIC ${CAND4_DAV1D_SRC} $<TARGET_OBJECTS:cand4-dav1d-8>)
foreach (t cand4-dav1d-8 cand4-dav1d)
    target_include_directories(${t} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gen/dav1d_config ${CMAKE_CURRENT_SOURCE_DIR}/gen
            ${CAND4_DAV1D} ${CAND4_DAV1D}/include ${CAND4_DAV1D}/include/dav1d)
    # its meson.build: C99, _GNU_SOURCE (POSIX), NDEBUG for release builds
    target_compile_definitions(${t} PRIVATE NDEBUG _GNU_SOURCE _FILE_OFFSET_BITS=64 DAV1D_BUILDING_DLL=0)
    set_target_properties(${t} PROPERTIES C_STANDARD 99 C_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON)
    target_compile_options(${t} PRIVATE -w -fomit-frame-pointer)
    target_link_libraries(${t} PRIVATE musl-lite)
endforeach ()
target_compile_definitions(cand4-dav1d-8 PRIVATE BITDEPTH=8)
target_include_directories(cand4-dav1d PUBLIC ${CAND4_DAV1D}/include)
find_package(Threads REQUIRED)
target_link_libraries(cand4-dav1d PUBLIC Threads::Threads)

add_library(elpida-candidate4-benchmarks Plugin.cpp Candidates4.cpp Av1Decode.cpp)
target_link_libraries(elpida-candidate4-benchmarks PUBLIC cand4-dav1d elpida-core elpida-platform elpida-common-tasks
        musl-lite)

# libaom 3.15.3 (b141d9c), unchanged: the encoder only, AOM_TARGET_CPU generic (its C code, no SIMD, no runtime CPU
# detection), so every target compiles the same C code.
set(AOM_TARGET_CPU generic CACHE STRING "" FORCE)
foreach (o CONFIG_AV1_DECODER ENABLE_EXAMPLES ENABLE_TESTS ENABLE_TOOLS ENABLE_DOCS ENABLE_TESTDATA CONFIG_LIBYUV
        CONFIG_WEBM_IO)
    set(${o} 0 CACHE BOOL "" FORCE)
endforeach ()
add_subdirectory(libs/aom EXCLUDE_FROM_ALL)
target_link_libraries(aom PRIVATE $<BUILD_INTERFACE:musl-lite>)
target_include_directories(elpida-candidate4-benchmarks PRIVATE libs/aom ${CMAKE_CURRENT_BINARY_DIR}/libs/aom)
target_sources(elpida-candidate4-benchmarks PRIVATE Av1Encode.cpp MlInt8.cpp MlFloat.cpp)
target_link_libraries(elpida-candidate4-benchmarks PUBLIC aom)

# Double-precision candidates (2026-12-22): Vallado's SGP4 (python-sgp4's extension/SGP4.cpp, unchanged) and GP regression.
add_library(cand4-sgp4 STATIC libs/sgp4/SGP4.cpp)
target_compile_options(cand4-sgp4 PRIVATE -w)
set_target_properties(cand4-sgp4 PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(cand4-sgp4 PRIVATE musl-lite)
target_sources(elpida-candidate4-benchmarks PRIVATE Sgp4Pass.cpp GpRegression.cpp)
target_link_libraries(elpida-candidate4-benchmarks PUBLIC cand4-sgp4)
