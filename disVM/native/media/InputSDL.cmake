# Copyright (c) 2026 bhgv
# EN: Reuse the same DVI1 tree and focused SDL2 source in standalone and embedded hosts.
# RU: Одно дерево DVI1 и источник SDL2 для автономных и встроенных хостов.
set(dvm_input_sources "${CMAKE_CURRENT_LIST_DIR}")
if(NOT TARGET disvm_input_tree)
    add_library(disvm_input_tree STATIC "${dvm_input_sources}/input_tree.c")
    target_include_directories(disvm_input_tree PUBLIC "${dvm_input_sources}")
    target_link_libraries(disvm_input_tree PUBLIC StyxRpc::serve)
    set_target_properties(disvm_input_tree PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)
endif()
if(NOT TARGET disvm_input_sdl)
    add_library(disvm_input_sdl STATIC
        "${dvm_input_sources}/input_sdl.c" "${dvm_input_sources}/input_sdl_map.c"
        "${dvm_input_sources}/input_sdl_keys.c")
    target_include_directories(disvm_input_sdl PRIVATE
        "${dvm_input_sources}/../../../flashVM/frontend/common"
        "${dvm_input_sources}/../../../flashVM/include")
    target_link_libraries(disvm_input_sdl PUBLIC disvm_input_tree)
    if(TARGET SDL2::SDL2)
        target_link_libraries(disvm_input_sdl PUBLIC SDL2::SDL2)
    elseif(TARGET SDL2-static)
        target_link_libraries(disvm_input_sdl PUBLIC SDL2-static)
    else()
        target_link_libraries(disvm_input_sdl PUBLIC SDL2)
    endif()
    set_target_properties(disvm_input_sdl PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
endif()
