# Copyright (c) 2026 bhgv
# EN: Complete original non-graphical lib9 selection and native Styx transports, using only this package.
# RU: Полный исходный неграфический lib9 и нативные транспорты Styx, только из этого пакета.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Hosted adapters require Linux; STYX_HOSTED=OFF builds the allocation-free codec")
endif()
find_package(Threads REQUIRED)
find_package(PythonInterp 3 REQUIRED)
set(src "${CMAKE_CURRENT_SOURCE_DIR}/vendor/inferno")
if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    set(arch amd64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(arch arm64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(riscv64|rv64)$")
    set(arch riscv64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(i[3-6]86|x86)$")
    set(arch 386)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm|armv7[a-z]*)$")
    set(arch arm)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(riscv32|rv32)$")
    set(arch riscv32)
else()
    message(FATAL_ERROR "Hosted architecture needs a reviewed lib9 selection")
endif()
execute_process(COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/support/sources.py" "${src}/lib9" "${arch}"
    OUTPUT_VARIABLE names OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE status)
if(NOT status EQUAL 0)
    message(FATAL_ERROR "Cannot select original lib9 sources")
endif()
# EN: Linux libc provides these C99 conversions, including in static musl builds.
# RU: Linux libc предоставляет эти преобразования C99 и при статической сборке musl.
list(REMOVE_ITEM names strtoll.c strtoull.c)
set(nine)
foreach(name ${names})
    if(name STREQUAL "fmt.c" OR name STREQUAL "errstr-posix.c")
        if(name STREQUAL "fmt.c")
            set(unit fmt)
        else()
            set(unit errstr)
        endif()
        list(APPEND nine "${src}/lib9/${name}")
    elseif(name STREQUAL "fmtlock.c")
        list(APPEND nine ports/posix/fmtlock.c)
    else()
        list(APPEND nine "${src}/lib9/${name}")
    endif()
endforeach()
if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    list(APPEND nine ports/linux32/fp.c)
endif()
add_library(styx_nine STATIC ${nine} "${src}/libmath/dtoa.c" "${src}/libmath/FPcontrol-Linux.c"
    "${src}/libmath/g_fmt.c" "${src}/libmath/gfltconv.c" support/host/decimal_sync.c ports/posix/fatal.c)
# EN: Keep the synchronized Inferno parser local to lib9 so static libc can supply strtod.
# RU: Оставить синхронизированный парсер в lib9, чтобы статическая libc могла предоставить strtod.
set_property(SOURCE "${src}/lib9/charstod.c" "${src}/lib9/fltfmt.c" APPEND PROPERTY
    COMPILE_DEFINITIONS strtod=styx_hosted_strtod)
set(lib9_headers "${src}/Linux/${arch}/include")
set(lib9_install_headers "${CMAKE_INSTALL_INCLUDEDIR}/styx/inferno/Linux/${arch}/include")
if(arch STREQUAL "arm" OR arch STREQUAL "riscv32")
    set(lib9_headers "${CMAKE_CURRENT_SOURCE_DIR}/ports/linux32/${arch}")
    set(lib9_install_headers "${CMAKE_INSTALL_INCLUDEDIR}/styx/linux32/${arch}")
    target_include_directories(styx_nine SYSTEM PUBLIC
        "$<BUILD_INTERFACE:${src}>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/styx/inferno>")
    install(FILES "${lib9_headers}/lib9.h" DESTINATION "${lib9_install_headers}")
endif()
target_include_directories(styx_nine SYSTEM PUBLIC
    "$<BUILD_INTERFACE:${lib9_headers}>" "$<BUILD_INTERFACE:${src}/include>"
    "$<INSTALL_INTERFACE:${lib9_install_headers}>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/styx/inferno/include>"
    PRIVATE "${src}/lib9")
target_compile_options(styx_nine PRIVATE -fno-strict-aliasing)
target_link_libraries(styx_nine PUBLIC Threads::Threads m)
add_library(styx_server STATIC "${src}/tools/libstyx/styxserver.c" "${src}/tools/libstyx/Posix.c"
    server/hosted_decode.c)
set_property(SOURCE "${src}/tools/libstyx/styxserver.c" APPEND PROPERTY
    COMPILE_DEFINITIONS convM2S=styx_hosted_request_decode)
target_include_directories(styx_server PRIVATE "${src}/tools/libstyx")
target_link_libraries(styx_server PUBLIC styx_nine)
add_library(styx_carrier STATIC remote_phy/phy.c remote_phy/select.c
    remote_phy/drivers/posix/fd.c remote_phy/drivers/posix/tcp.c)
target_include_directories(styx_carrier PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/remote_phy>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/styx/phy>")
add_library(styx_bidir STATIC remote_phy/mux/channel.c remote_phy/mux/life.c
    remote_phy/mux/pump.c remote_phy/mux/queue.c remote_phy/mux/wait.c)
target_link_libraries(styx_bidir PUBLIC styx_carrier Threads::Threads)
add_library(styx_walk STATIC walk/walk.c walk/wire.c walk/packet.c)
target_include_directories(styx_walk PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/walk>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/styx/walk>")
target_link_libraries(styx_walk PUBLIC styx_wire Threads::Threads)
add_library(styx_client STATIC client/session.c client/traversal.c client/fid.c client/clunk.c client/walk.c client/open.c
    client/operation.c client/forget.c client/io.c client/stat.c client/fd.c client/phy.c client/cancel.c client/mux.c
    client/mux_loop.c client/heartbeat.c client/life.c)
target_include_directories(styx_client PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/client>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/styx/client>")
target_link_libraries(styx_client PUBLIC styx_nine styx_carrier styx_walk Threads::Threads)
add_library(styx_phy_server STATIC server/phy/core.c server/phy/backend.c server/phy/io.c server/phy/lifetime.c
    server/phy/traversal.c server/phy/traversal_fids.c server/hosted_decode.c)
set_property(SOURCE server/phy/core.c APPEND PROPERTY
    COMPILE_DEFINITIONS convM2S=styx_hosted_request_decode)
target_include_directories(styx_phy_server PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/server/phy>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/styx/server>" PRIVATE "${src}/tools/libstyx")
target_link_libraries(styx_phy_server PUBLIC styx_nine styx_carrier styx_walk Threads::Threads)
foreach(target nine server carrier bidir walk client phy_server)
    add_library(Styx::${target} ALIAS styx_${target})
    set_target_properties(styx_${target} PROPERTIES EXPORT_NAME ${target} C_STANDARD 99 C_STANDARD_REQUIRED YES)
    list(APPEND styx_targets styx_${target})
endforeach()
install(DIRECTORY "${src}/Linux" "${src}/include" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/styx/inferno)
install(DIRECTORY client/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/styx/client FILES_MATCHING PATTERN "*.h" PATTERN "*.inc")
install(DIRECTORY remote_phy/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/styx/phy FILES_MATCHING PATTERN "*.h" PATTERN "*.inc")
install(DIRECTORY walk/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/styx/walk FILES_MATCHING PATTERN "*.h" PATTERN "*.inc")
install(FILES server/phy/server.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/styx/server)
