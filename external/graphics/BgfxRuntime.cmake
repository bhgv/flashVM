# Copyright (c) 2026 bhgv
# EN: Optional static bgfx core linkage, isolated from the C89/C++98 VM.
# RU: Необязательная статическая линковка ядра bgfx, отдельно от C89/C++98 VM.


# EN: Configure one private C++ provider target (target is its CMake name).
# Use explicit compiler flags because CMake 3.10 does not know C++20.
# The selected upstream x86 SIMD baseline is SSE4.2, not a VM requirement.
# RU: Настроить отдельную C++-цель target. CMake 3.10 не знает C++20,
# поэтому используются флаги компилятора. SSE4.2 нужен этой версии
# upstream на x86, а не самой VM.
function(fvm_bgfx_modern_cpp target)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 98 CXX_STANDARD_REQUIRED OFF CXX_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(${target} PRIVATE /std:c++20 /Zc:__cplusplus /Zc:preprocessor)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # Use the per-source COMPILE_FLAGS mechanism supported in 3.10.
        # It is appended after the CMake-generated -std=c++98.
        get_target_property(sources ${target} SOURCES)
        foreach(source ${sources})
            set_property(SOURCE "${source}" APPEND_STRING PROPERTY COMPILE_FLAGS " -std=c++20")
        endforeach()
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64|i[3-6]86|x86)$")
            target_compile_options(${target} PRIVATE -msse4.2)
        endif()
    else()
        message(FATAL_ERROR "Unverified C++20 compiler for optional bgfx core")
    endif()
    target_compile_definitions(${target} PRIVATE BX_CONFIG_DEBUG=0)
endfunction()


# EN: Build checked-in core sources only; Noop validates linkage, not rendering.
# The only enabled runtime profile here is headless Noop. No installed GPU SDK,
# custom codecs, shader compiler, examples or tests from upstream are used.
# RU: Собрать только включённое ядро; Noop проверяет линковку, не рисование.
# Пока доступен профиль Noop без GPU SDK, кодеков, компилятора шейдеров
# и сторонних примеров/тестов.
function(fvm_add_bgfx_core)
    set(bx "${CMAKE_CURRENT_SOURCE_DIR}/bx/upstream")
    set(bimg "${CMAKE_CURRENT_SOURCE_DIR}/bimg/upstream")
    set(bgfx "${CMAKE_CURRENT_SOURCE_DIR}/bgfx/upstream")
    set(astc "${bimg}/3rdparty/astc-encoder")
    find_package(Threads REQUIRED)
    file(GLOB bx_sources "${bx}/src/*.cpp")
    list(REMOVE_ITEM bx_sources "${bx}/src/amalgamated.cpp")
    add_library(fvm_graphics_bx STATIC ${bx_sources})
    fvm_bgfx_modern_cpp(fvm_graphics_bx)
    target_include_directories(fvm_graphics_bx PRIVATE "${bx}/include")
    if(WIN32)
        if(MINGW)
            target_include_directories(fvm_graphics_bx PRIVATE "${bx}/include/compat/mingw")
        else()
            target_include_directories(fvm_graphics_bx PRIVATE "${bx}/include/compat/msvc")
        endif()
        target_link_libraries(fvm_graphics_bx PUBLIC psapi Threads::Threads)
    elseif(APPLE)
        target_include_directories(fvm_graphics_bx PRIVATE "${bx}/include/compat/osx")
        target_link_libraries(fvm_graphics_bx PUBLIC "-framework Foundation" Threads::Threads)
    elseif(UNIX)
        target_include_directories(fvm_graphics_bx PRIVATE "${bx}/include/compat/linux")
        target_link_libraries(fvm_graphics_bx PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
        if(ANDROID)
            target_link_libraries(fvm_graphics_bx PUBLIC log)
        else()
            target_link_libraries(fvm_graphics_bx PUBLIC rt)
        endif()
    endif()

    add_library(fvm_graphics_bimg STATIC
        "${bimg}/src/image.cpp"
        "${bimg}/src/image_encode_wic.cpp"
        "${astc}/astcenc-amalgamated.cpp"
        "${astc}/source/astcenc_symbolic_physical.cpp")
    fvm_bgfx_modern_cpp(fvm_graphics_bimg)
    target_include_directories(fvm_graphics_bimg PRIVATE
        "${bimg}/include" "${bx}/include" "${astc}/include")
    target_link_libraries(fvm_graphics_bimg PUBLIC fvm_graphics_bx)
    file(GLOB bgfx_sources "${bgfx}/src/*.cpp")
    list(REMOVE_ITEM bgfx_sources "${bgfx}/src/amalgamated.cpp")
    add_library(fvm_graphics_bgfx STATIC ${bgfx_sources})
    fvm_bgfx_modern_cpp(fvm_graphics_bgfx)
    target_compile_definitions(fvm_graphics_bgfx PRIVATE
        BGFX_CONFIG_RENDERER_OPENGL=0 BGFX_CONFIG_VIDEO=0 BGFX_CONFIG_C99_API=1)
    target_include_directories(fvm_graphics_bgfx PRIVATE
        "${bx}/include" "${bimg}/include" "${bgfx}/3rdparty"
        "${bgfx}/3rdparty/khronos" "${bgfx}/include")
    target_link_libraries(fvm_graphics_bgfx PUBLIC fvm_graphics_bimg)
    add_executable(fvm_graphics_bgfx_noop_test tests/bgfx_noop.c)
    set_target_properties(fvm_graphics_bgfx_noop_test PROPERTIES
        C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF LINKER_LANGUAGE CXX)
    target_include_directories(fvm_graphics_bgfx_noop_test PRIVATE
        "${bgfx}/include" "${bx}/include")
    target_link_libraries(fvm_graphics_bgfx_noop_test PRIVATE fvm_graphics_bgfx)
    message(STATUS "Vendored bgfx static core enabled: Noop only, not a GPU renderer")
endfunction()
