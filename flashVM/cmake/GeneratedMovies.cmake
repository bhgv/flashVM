# Copyright (c) 2026 bhgv
# EN: Build tutorial and independent compiler fixtures from sources.
# RU: Собирать учебные и независимые компиляторные тесты из исходников.

# EN: A library-only configuration does not require the fixture tools.
# RU: Сборка одной библиотеки не требует инструментов для тестовых фильмов.
set(FVM_PLAYER_FIXTURES "${CMAKE_CURRENT_BINARY_DIR}/generated-player")
set(FVM_DOCUMENT_FIXTURES "${CMAKE_CURRENT_BINARY_DIR}/generated-avm2")
if(FVM_BUILD_TESTS OR FVM_BUILD_EXAMPLES OR FVM_BUILD_DESKTOP_FRONTEND)
    find_package(PythonInterp 3 REQUIRED)
    # EN: All tutorial audio is generated without external encoders.
    # RU: Все учебные звуки формируются без внешних кодировщиков.
    file(GLOB_RECURSE player_inputs "${PROJECT_SOURCE_DIR}/examples/player/*.py"
        "${PROJECT_SOURCE_DIR}/examples/player/*.as" "${PROJECT_SOURCE_DIR}/examples/player/*.txt")
    add_custom_target(fvm_player_movies ALL
        COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/build_player_movies.py"
            --output "${FVM_PLAYER_FIXTURES}"
        DEPENDS "${PROJECT_SOURCE_DIR}/scripts/build_player_movies.py" ${player_inputs}
        VERBATIM)
endif()

if(FVM_BUILD_TESTS)
    add_test(NAME flashvm_tests_player_movie_generation
        COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/test_player_movie_generation.py")
    find_program(FVM_SWF9_MXMLC NAMES mxmlc mxmlc.exe mxmlc.bat HINTS "$ENV{FLEX_HOME}/bin")
    if(FVM_SWF9_MXMLC)
        file(GLOB document_sources "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/demo/*.as")
        add_custom_target(fvm_document_movies ALL
            COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/build-document-movies.py"
                --mxmlc "${FVM_SWF9_MXMLC}" --output "${FVM_DOCUMENT_FIXTURES}"
            DEPENDS ${document_sources}
                "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/build-document-movies.py"
            VERBATIM)
    else()
        message(STATUS "Flex mxmlc not configured: independent SWF9 document tests are explicitly disabled; set FLEX_HOME or FVM_SWF9_MXMLC")
    endif()
endif()

if(FVM_BUILD_TESTS)
    set(FVM_TEST_FONT_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated-fonts/fixtures")
    execute_process(COMMAND "${PYTHON_EXECUTABLE}" -c "import fontTools"
        RESULT_VARIABLE fonttools_status)
    if(NOT fonttools_status EQUAL 0)
        message(FATAL_ERROR "FlashVM test font sources require Python fontTools. Install fontTools or configure FVM_BUILD_TESTS=OFF.")
    endif()
    add_custom_target(fvm_test_fonts ALL
        COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/generate_test_font.py"
            --output "${FVM_TEST_FONT_DIR}"
        COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/font4/build_face.py"
            --output "${FVM_TEST_FONT_DIR}/avm2/font4/face.inc"
        DEPENDS "${PROJECT_SOURCE_DIR}/scripts/generate_test_font.py"
            "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/font4/build_face.py" VERBATIM)
    include_directories("${CMAKE_CURRENT_BINARY_DIR}/generated-fonts")
endif()
