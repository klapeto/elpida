project("Elpida encryption benchmarks" VERSION ${ELPIDA_VERSION}
        DESCRIPTION "Elpida encryption benchmarks"
        HOMEPAGE_URL ${ELPIDA_WEBSITE}
        LANGUAGES CXX C)

include(../../../cmake-modules/EmbedAssets.cmake)

# The input of the SHA-256 and AES-256-GCM benchmarks: the archive of real files that the Zlib decompression benchmark
# decompresses (src/Benchmarks/Compression/Assets/README.md), extracted before the timed part
set(ENCRYPTION_BENCHMARK_EMBEDDED_SOURCES)
elpida_embed_file(ENCRYPTION_BENCHMARK_EMBEDDED_SOURCES Elpida::Benchmarks::Encryption
        "${CMAKE_CURRENT_SOURCE_DIR}/../Compression/Assets/ZlibDecompressionInput.zz" ArchiveInput)

add_library(elpida-encryption-benchmarks
        ${ENCRYPTION_BENCHMARK_EMBEDDED_SOURCES}
        Plugin.cpp
        InflateTask.cpp
        Sha256Task.cpp
        Sha256Benchmark.cpp
        AesGcmRecordsTask.cpp
        AesGcmBenchmark.cpp
        ChaCha20Poly1305RecordsTask.cpp
        ChaCha20Poly1305Benchmark.cpp
        EcdsaSignTask.cpp
        EcdsaSignBenchmark.cpp
        RSAEncryptTask.cpp
        RSADecryptTask.cpp
        RSAEncryptionBenchmark.cpp
        RSADecryptionBenchmark.cpp
        AESEncryptTask.cpp
        Utilities.cpp
        AESDecryptTask.cpp
        AESEncryptionBenchmark.cpp
        AESDecryptionBenchmark.cpp
)

if(MSYS OR MINGW OR MSVC)
    # hack to make sure it is linked correctly. Cmake messes the order when crypto is defined and links ws2_32 before crypto
    # `crypto` target is used to ensure is is built before building this
    target_link_libraries(elpida-encryption-benchmarks PUBLIC crypto ${CRYPTO_CUSTOM_LIB_PATH} ws2_32 crypt32 zlibstatic)
else()
    target_link_libraries(elpida-encryption-benchmarks PUBLIC crypto ${CRYPTO_CUSTOM_LIB_PATH} zlibstatic)
endif()

target_include_directories(elpida-encryption-benchmarks PRIVATE ${ZLIB_INCLUDE_DIRECTORIES})
target_link_libraries(elpida-encryption-benchmarks PUBLIC elpida-core elpida-platform elpida-common-tasks musl-lite)

if (ELPIDA_INSTALL_PREDEFINED_BENCHMARK_LIBRARIES)
    install(TARGETS elpida-encryption-benchmarks ARCHIVE)
endif ()