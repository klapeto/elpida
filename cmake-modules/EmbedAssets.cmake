# Helpers to embed benchmark inputs at build time (EmbedFile.cmake, EmbedFileSet.cmake).
#
# elpida_embed_file(<sources var> <namespace> <file> <name>)
#   Adds a generated source defining <name>[] and <name>_SIZE to <sources var>.
# elpida_embed_file_set(<sources var> <namespace> <directory> <name>)
#   <directory>/documents.txt lists the documents of the set in order. Adds a generated source defining <name>[],
#   <name>_OFFSETS[] and <name>_COUNT to <sources var>.

set(ELPIDA_EMBED_FILE_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/EmbedFile.cmake")
set(ELPIDA_EMBED_FILE_SET_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/EmbedFileSet.cmake")

function(elpida_embed_file SOURCES_VAR NAMESPACE INPUT NAME)
    set(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${NAME}.cpp")
    get_filename_component(INPUT_FILE_NAME "${INPUT}" NAME)
    add_custom_command(
            OUTPUT "${OUTPUT}"
            COMMAND ${CMAKE_COMMAND} -DINPUT=${INPUT} -DOUTPUT=${OUTPUT} -DNAMESPACE=${NAMESPACE} -DNAME=${NAME}
            -P "${ELPIDA_EMBED_FILE_SCRIPT}"
            DEPENDS "${INPUT}" "${ELPIDA_EMBED_FILE_SCRIPT}"
            COMMENT "Embedding ${INPUT_FILE_NAME}"
            VERBATIM)
    set(${SOURCES_VAR} ${${SOURCES_VAR}} "${OUTPUT}" PARENT_SCOPE)
endfunction()

function(elpida_embed_file_set SOURCES_VAR NAMESPACE DIRECTORY NAME)
    set(MANIFEST "${DIRECTORY}/documents.txt")
    set(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${NAME}.cpp")
    file(STRINGS "${MANIFEST}" SET_FILES)
    list(TRANSFORM SET_FILES PREPEND "${DIRECTORY}/")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${MANIFEST}")
    add_custom_command(
            OUTPUT "${OUTPUT}"
            COMMAND ${CMAKE_COMMAND} -DMANIFEST=${MANIFEST} -DOUTPUT=${OUTPUT} -DNAMESPACE=${NAMESPACE} -DNAME=${NAME}
            -P "${ELPIDA_EMBED_FILE_SET_SCRIPT}"
            DEPENDS "${MANIFEST}" ${SET_FILES} "${ELPIDA_EMBED_FILE_SET_SCRIPT}"
            COMMENT "Embedding the ${NAME} set"
            VERBATIM)
    set(${SOURCES_VAR} ${${SOURCES_VAR}} "${OUTPUT}" PARENT_SCOPE)
endfunction()
