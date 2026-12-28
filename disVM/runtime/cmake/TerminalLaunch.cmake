# Copyright (c) 2026 bhgv
# EN: Link the optional one-shot launcher against the source-matched native SDK.
# RU: Связать необязательный лаунчер с нативным SDK той же версии.
set(DVM_TERMINAL_LAUNCH_SDK "" CACHE PATH "Build directory of the source-matched Linux native Styx SDK")
option(DVM_TERMINAL_MESSAGE_LANES "Build the mounted DisVM adaptive UniBus exchange" OFF)
if(DVM_TERMINAL_MESSAGE_LANES AND NOT DVM_TERMINAL_LAUNCH_SDK)
    message(FATAL_ERROR "DVM_TERMINAL_MESSAGE_LANES requires DVM_TERMINAL_LAUNCH_SDK")
endif()
if(DVM_TERMINAL_LAUNCH_SDK)
    set(terminal_launch_archives
        terminal/order/files/libstyx_ordered_files.a
        terminal/libstyx_terminal_route.a
        terminal/order/broker/libstyx_terminal_ordered.a
        terminal/order/libstyx_terminal_order.a
        terminal/libstyx_terminal_ui.a
        terminal/libstyx_terminal.a
        terminal/libstyx_unibus_server.a
        server/phy/libinfernostyx_phy.a
        movie/libstyx_movie_protocol.a
        launch/libstyx_launch.a
        vfs/libstyx_namespace_fixture.a
        vfs/libstyx_vfs.a
        client/libstyx_client.a
        client/walk/libvfs_walk.a
        client/remote_phy/libremote_phy_mux.a
        client/remote_phy/libremote_phy.a
        lib9/lib9.a)
    set(terminal_launch_libraries)
    foreach(archive IN LISTS terminal_launch_archives)
        set(path "${DVM_TERMINAL_LAUNCH_SDK}/${archive}")
        if(NOT EXISTS "${path}")
            message(FATAL_ERROR "Missing launch SDK archive: ${path}. Build the terminal-ordered-files SDK target.")
        endif()
        list(APPEND terminal_launch_libraries "${path}")
    endforeach()
    set(launch_listener_source "${root}/disVM/limbo/styxlaunchlistener.b")
    set(launch_listener_embed "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedLaunchListener.cmake")
    set(launch_listener_dis "${CMAKE_CURRENT_BINARY_DIR}/styxlaunchlistener.dis")
    set(launch_listener_header "${CMAKE_CURRENT_BINARY_DIR}/styxlaunchlistener_image.h")
    add_custom_command(OUTPUT "${launch_listener_header}" BYPRODUCTS "${launch_listener_dis}"
        COMMAND "$<TARGET_FILE:limbo_dis>" -I "${root}/disVM/module"
            -o "${launch_listener_dis}" "${launch_listener_source}"
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=${launch_listener_dis}" "-DOUTPUT=${launch_listener_header}"
            -P "${launch_listener_embed}"
        DEPENDS limbo_dis "${launch_listener_source}" "${root}/disVM/module/vfsnative.m"
            "${launch_listener_embed}" VERBATIM)
    set(live_owner_dis "${CMAKE_CURRENT_BINARY_DIR}/live-module-owner.dis")
    set(live_owner_header "${CMAKE_CURRENT_BINARY_DIR}/live_module_owner_image.h")
    file(GLOB live_owner_sources "${root}/disVM/limbo/scalarowner*.b")
    add_custom_command(OUTPUT "${live_owner_header}" BYPRODUCTS "${live_owner_dis}"
        COMMAND "$<TARGET_FILE:limbo_dis>" -D RG -I "${root}/disVM/module"
            -I "${root}/disVM/upstream/module" -o "${live_owner_dis}" "${root}/disVM/limbo/scalarowner.b"
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=${live_owner_dis}" "-DOUTPUT=${live_owner_header}"
            "-DSYMBOL=live_module_owner_image" -P "${launch_listener_embed}"
        DEPENDS limbo_dis ${live_owner_sources} "${root}/disVM/module/vfsnative.m"
            "${launch_listener_embed}" VERBATIM)
    set(live_module_sources terminal_launch/live_modules.c terminal_launch/live_module_control.c
        terminal_launch/live_module_routes.c terminal_launch/live_module_guest.c vfs/live_module_owner.c)
    target_sources(disvm PRIVATE "${live_owner_header}" terminal_launch/live_modules.c
        terminal_launch/live_module_control.c terminal_launch/live_module_routes.c terminal_launch/live_module_guest.c)
    target_sources(disvm PRIVATE "${launch_listener_header}")
    target_include_directories(disvm PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_sources(disvm PRIVATE migration/mounted.c migration/disconnect.c terminal_launch/cli.c terminal_launch/config.c terminal_launch/mount.c terminal_launch/serve.c terminal_launch/library.c terminal_launch/local_pair.c terminal_launch/mount_assets.c)
    target_sources(disvm PRIVATE terminal_launch/flashvm_serve.c terminal_launch/debug_display.c)
    target_compile_definitions(disvm PRIVATE DVM_TERMINAL_LAUNCH=1)
    target_include_directories(disvm PRIVATE "${root}/lib/styxrpc/include")
    set(launch_sources migration/mounted.c migration/disconnect.c terminal_launch/cli.c terminal_launch/config.c terminal_launch/mount.c
        terminal_launch/serve.c terminal_launch/library.c terminal_launch/flashvm_serve.c
        terminal_launch/debug_display.c ${live_module_sources})
    set(launch_includes
        "${root}/lib/styxrpc/include"
        "${root}/disVM/native/client" "${root}/disVM/native/terminal"
        "${root}/disVM/native/terminal/order" "${root}/disVM/native/vfs"
        "${root}/disVM/native/launch" "${CMAKE_CURRENT_SOURCE_DIR}/vfs"
        "${root}/disVM/host/traversal" "${root}/remote_phy")
    # EN: Adapt the shared message client to use an already selected FlashVM device fid.
    # RU: Адаптировать общий клиент сообщений к fid выбранного устройства FlashVM.
    set(message_client_source "${root}/lib/styxrpc/src/message_client.c")
    set(message_client "${CMAKE_CURRENT_BINARY_DIR}/disvm_styx_message_client.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${message_client_source}")
    file(READ "${message_client_source}" message_client_text)
    string(REPLACE "    int pumping;" "    int forwarded; /* A mounted device supplies ordinary read offsets. */\n    int pumping;"
        message_client_text "${message_client_text}")
    string(REPLACE "#include \"message_workers.inc\"" "#include \"terminal_launch/flashvm_message_workers.inc\""
        message_client_text "${message_client_text}")
    string(APPEND message_client_text "\n#include \"terminal_launch/flashvm_message_fid.inc\"\n")
    file(GENERATE OUTPUT "${message_client}" CONTENT "${message_client_text}")
    set_source_files_properties("${message_client}" PROPERTIES GENERATED TRUE)
    set(styxrpc_terminal_sources
        terminal_launch/flashvm_device.c
        terminal_launch/flashvm_port_file.c
        terminal_launch/paired_ui.c
        terminal_launch/paired_relay.c
        terminal_launch/paired_exchange.c
        terminal_launch/named_channels.c
        terminal_launch/module_refs.c
        terminal_launch/executable_nodes.c
        terminal_launch/exec_mailbox.c
        terminal_launch/exec_names.c
        "${root}/lib/styxrpc/src/node_service.c"
        "${root}/lib/styxrpc/src/call_diagnostics.c"
        "${root}/lib/styxrpc/src/named_channel.c"
        "${root}/lib/styxrpc/src/named_cell_store.c"
        "${root}/lib/styxrpc/src/named_cell_wire.c"
        "${root}/lib/styxrpc/src/named_structured_wire.c"
        "${root}/lib/styxrpc/src/named_channel_path.c"
        "${root}/lib/styxrpc/src/named_srecord.c"
        "${root}/lib/styxrpc/src/named_srecord_container.c"
        "${root}/lib/styxrpc/src/exchange.c"
        "${root}/lib/styxrpc/src/exchange_record.c"
        "${root}/lib/styxrpc/src/value_codec.c"
        "${root}/lib/styxrpc/src/unibus_terminal.c"
        "${root}/lib/styxrpc/src/message_port.c"
        "${message_client}"
        "${root}/lib/styxrpc/src/vfs.c"
        "${root}/lib/styxrpc/src/vfs_client.c"
        "${root}/lib/styxrpc/src/vfs_int.c"
        "${root}/lib/styxrpc/src/vfs_control.c"
        "${root}/lib/styxrpc/protocol/bulk_control.c"
        "${root}/lib/styxrpc/protocol/module_ref.c"
        "${root}/lib/styxrpc/src/variable_ref_client.c"
        "${root}/lib/styxrpc/src/module_ref_port.c")
    if(DVM_TERMINAL_MESSAGE_LANES)
        find_package(OpenSSL 1.1.1 REQUIRED COMPONENTS SSL)
        list(APPEND styxrpc_terminal_sources terminal_launch/paired_lanes.c
            terminal_launch/paired_lanes_config.c
            "${root}/lib/styxrpc/src/bulk_tcp.c" "${root}/lib/styxrpc/src/bulk_tcp_tls.c"
            "${root}/lib/styxrpc/src/bulk_tcp_worker.c" "${root}/lib/styxrpc/src/message_lanes.c"
            "${root}/lib/styxrpc/src/message_lanes_control.c" "${root}/lib/styxrpc/src/message_lanes_parallel.c"
            "${root}/lib/styxrpc/src/message_lanes_schedule.c" "${root}/lib/styxrpc/src/message_lanes_tcp.c")
        target_compile_definitions(disvm PRIVATE DVM_TERMINAL_MESSAGE_LANES=1)
        target_link_libraries(disvm PRIVATE OpenSSL::SSL)
    endif()
    target_sources(disvm PRIVATE ${styxrpc_terminal_sources})
    set(styxrpc_terminal_includes
        "${root}/lib/styxrpc/include" "${root}/lib/styxrpc/protocol" "${root}/lib/styxrpc/src"
        "${root}/disVM/native/client" "${root}/disVM/native/vfs"
        "${root}/disVM/native"
        "${root}/disVM/native/terminal" "${root}/disVM/native/terminal/order" "${root}/remote_phy")
    if(CMAKE_VERSION VERSION_LESS 3.11)
        # Keep these quoted headers ahead of the target includes, including its other client.h.
        foreach(group launch styxrpc_terminal)
            set(flags "")
            foreach(directory IN LISTS ${group}_includes)
                string(APPEND flags " -iquote \"${directory}\"")
            endforeach()
            set_property(SOURCE ${${group}_sources} APPEND_STRING PROPERTY COMPILE_FLAGS "${flags}")
        endforeach()
    else()
        set_property(SOURCE ${launch_sources} APPEND PROPERTY INCLUDE_DIRECTORIES ${launch_includes})
        set_property(SOURCE ${styxrpc_terminal_sources} APPEND PROPERTY INCLUDE_DIRECTORIES ${styxrpc_terminal_includes})
    endif()
    target_link_libraries(disvm PRIVATE "-Wl,--start-group" ${terminal_launch_libraries} "-Wl,--end-group")
endif()
