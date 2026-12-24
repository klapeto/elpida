function(generate_environment_file file command)
    set(ENV_FILE ${file})
    file(WRITE ${ENV_FILE} "#!/bin/bash\n")

    file(APPEND ${ENV_FILE} "export CC=\"${CMAKE_C_COMPILER}\"\n")
    file(APPEND ${ENV_FILE} "export CXX=\"${CMAKE_CXX_COMPILER}\"\n")
    file(APPEND ${ENV_FILE} "export STRIP=\"${CMAKE_STRIP}\"\n")

    if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
        execute_process(COMMAND ${CMAKE_C_COMPILER} -dumpmachine OUTPUT_STRIP_TRAILING_WHITESPACE OUTPUT_VARIABLE TRIPLE)
    elseif (CMAKE_C_COMPILER_ID STREQUAL "Clang")
        set(TRIPLE ${TARGET_TRIPLE})
    endif ()

    # The build type's flags (-O3 -DNDEBUG for Release) too: a configure script given CFLAGS drops its own optimization
    # level (OpenSSL's -O3, autoconf's -O2), so without them the library is built at -O0.
    string(TOUPPER "${CMAKE_BUILD_TYPE}" BUILD_TYPE_UPPER)
    set(CFLAGS "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${BUILD_TYPE_UPPER}}")
    set(CXXFLAGS "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${BUILD_TYPE_UPPER}}")

    if (CMAKE_C_LINK_MODE STREQUAL "DRIVER")
        set(CFLAGS "${CFLAGS} ${CMAKE_C_USING_LINKER_LLD} -Wno-unused-command-line-argument")
    endif ()
    if (CMAKE_CXX_LINK_MODE STREQUAL "DRIVER")
        set(CXXFLAGS "${CXXFLAGS} ${CMAKE_CXX_USING_LINKER_LLD} -Wno-unused-command-line-argument")
    endif ()

    file(APPEND ${ENV_FILE} "export AR=\"${CMAKE_AR}\"\n")
    file(APPEND ${ENV_FILE} "export RANLIB=\"${CMAKE_RANLIB}\"\n")
    file(APPEND ${ENV_FILE} "export CFLAGS=\"${CFLAGS}\"\n")
    file(APPEND ${ENV_FILE} "export CXXFLAGS=\"${CXXFLAGS}\"\n")
    file(APPEND ${ENV_FILE} "export TRIPLE=\"${TRIPLE}\"\n")
    file(APPEND ${ENV_FILE} "export SYSROOT=\"${CMAKE_SYSROOT}\"\n")
    file(APPEND ${ENV_FILE} ${command})
    file(CHMOD ${ENV_FILE} PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_WRITE GROUP_EXECUTE WORLD_READ WORLD_WRITE WORLD_EXECUTE)
endfunction()
