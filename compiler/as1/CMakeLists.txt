# Copyright (c) 2026 bhgv
# EN: Configure the AS1 syntax frontend and its optional AVM1 code generator.
# RU: Настроить синтаксический анализатор AS1 и генератор кода AVM1.
cmake_minimum_required(VERSION 3.10)
project(as1_compiler VERSION 0.4.0 LANGUAGES C)
include(CTest)
add_subdirectory(frontend)

set(view_root "${CMAKE_CURRENT_SOURCE_DIR}/../as2/view")
if(NOT EXISTS "${view_root}/backend.cmake")
  set(view_root "")
endif()
set(AS1_AVM1_VIEW_ROOT "${view_root}" CACHE PATH "AVM1 View backend source directory for AS1")
if(AS1_AVM1_VIEW_ROOT)
  add_subdirectory(view)
endif()
