# Copyright (c) 2026 bhgv
# EN: Build the same hosted C SDK from workspace sources for Linux64.
# RU: Собрать тот же хостовый C SDK из исходников проекта для Linux64.

# The original Inferno C sources use their own compiler flags.
set_property(DIRECTORY PROPERTY COMPILE_OPTIONS "")
set(CMAKE_C_EXTENSIONS ON)
set(FVM_STYXRPC_BUNDLED ON)
set(styx_libraries "${PROJECT_SOURCE_DIR}/../lib")
add_subdirectory("${styx_libraries}/libunibus" unibus EXCLUDE_FROM_ALL)
add_subdirectory("${styx_libraries}/styx" styx EXCLUDE_FROM_ALL)
add_subdirectory("${styx_libraries}/styxrpc" styxrpc EXCLUDE_FROM_ALL)

# Match the installed SDK's system includes for the VM's C89/C++98 units.
foreach(component styx_client styx_nine styx_carrier styx_walk styx_phy_server)
    get_target_property(headers ${component} INTERFACE_INCLUDE_DIRECTORIES)
    set_property(TARGET ${component} APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${headers}")
endforeach()
