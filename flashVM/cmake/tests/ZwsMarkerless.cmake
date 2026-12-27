# Copyright (c) 2026 bhgv
# EN: Optional independent liblzma >= 5.4 test encoder; no FlashVM linkage.
# RU: Необязательный независимый тестовый кодировщик liblzma >= 5.4; без связи с FlashVM.

option(FVM_TEST_ZWS_MARKERLESS "Test independently encoded markerless ZWS" OFF)

if(FVM_TEST_ZWS_MARKERLESS)
    if(NOT FVM_BUILD_TESTS OR NOT FVM_RUFFLE_ASC_ROOT OR CMAKE_CROSSCOMPILING)
        message(FATAL_ERROR "Markerless ZWS test needs native tests and FVM_RUFFLE_ASC_ROOT")
    endif()
    find_package(LibLZMA 5.4 REQUIRED)
    add_executable(fvm_test_zws_markerless
        "${PROJECT_SOURCE_DIR}/tests/fixtures/avm2/swf13/markerless_encoder.c")
    set_target_properties(fvm_test_zws_markerless PROPERTIES
        C_STANDARD 90 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    target_include_directories(fvm_test_zws_markerless PRIVATE ${LIBLZMA_INCLUDE_DIRS})
    target_link_libraries(fvm_test_zws_markerless PRIVATE ${LIBLZMA_LIBRARIES})
    set(FVM_ZWS_MARKERLESS_ARGS
        --markerless-encoder "$<TARGET_FILE:fvm_test_zws_markerless>")
else()
    set(FVM_ZWS_MARKERLESS_ARGS "")
endif()
