# Copyright (c) 2027 bhgv
# EN: Build the selected unmodified OCCT toolkits as private shared dependencies.
# RU: Собирать выбранные неизменённые модули OCCT как разделяемые зависимости.
cmake_minimum_required(VERSION 3.10)
include(ExternalProject)
set(FVM_OCCT_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/upstream" CACHE PATH "OCCT source tree (bundled by default)")
set(FVM_OCCT_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/kernel" CACHE PATH "Private OCCT build directory")
set(FVM_OCCT_INSTALL_DIR "${CMAKE_CURRENT_BINARY_DIR}/sdk" CACHE PATH "Private OCCT installation")
set(FVM_OCCT_JOBS "" CACHE STRING "Optional explicit parallel jobs for the OCCT Makefiles")
set(FVM_OCCT_RELEASE_FLAGS "" CACHE STRING "Optional OCCT release C++ flags")
set(kits TKernel TKMath TKG2d TKG3d TKGeomBase TKBRep TKGeomAlgo TKTopAlgo TKPrim TKShHealing TKBO TKBool TKFillet TKOffset TKMesh TKFeat)
if(APPLE)
    set(origin "@loader_path")
else()
    set(origin "\$ORIGIN")
endif()
set(kernel_args
    "-DBUILD_LIBRARY_TYPE:STRING=Shared"
    "-DBUILD_PATCH:PATH=${CMAKE_CURRENT_SOURCE_DIR}/profile"
    "-DBUILD_RESOURCES:BOOL=OFF"
    "-DBUILD_MODULE_FoundationClasses:BOOL=ON"
    "-DBUILD_MODULE_ModelingData:BOOL=ON"
    "-DBUILD_MODULE_ModelingAlgorithms:BOOL=OFF"
    "-DBUILD_MODULE_Visualization:BOOL=OFF"
    "-DBUILD_MODULE_ApplicationFramework:BOOL=OFF"
    "-DBUILD_MODULE_DataExchange:BOOL=OFF"
    "-DBUILD_MODULE_Draw:BOOL=OFF"
    "-DBUILD_ADDITIONAL_TOOLKITS:STRING=TKOffset|TKMesh|TKFeat"
    "-DINSTALL_DIR:PATH=${FVM_OCCT_INSTALL_DIR}"
    "-DINSTALL_DIR_INCLUDE:PATH=include/opencascade"
    "-DINSTALL_DIR_LIB:PATH=lib"
    "-DINSTALL_DIR_BIN:PATH=bin"
    "-DINSTALL_DIR_WITH_VERSION:BOOL=OFF"
    "-DINSTALL_SAMPLES:BOOL=OFF"
    "-DINSTALL_TEST_CASES:BOOL=OFF"
    "-DUSE_TBB:BOOL=OFF"
    "-DUSE_FREETYPE:BOOL=OFF"
    "-DUSE_TK:BOOL=OFF"
    "-DUSE_XLIB:BOOL=OFF"
    "-DCMAKE_BUILD_TYPE:STRING=Release"
    "-DCMAKE_INSTALL_RPATH:STRING=${origin}"
    "-DCMAKE_C_COMPILER:FILEPATH=${CMAKE_C_COMPILER}"
    "-DCMAKE_CXX_COMPILER:FILEPATH=${CMAKE_CXX_COMPILER}")
if(CMAKE_TOOLCHAIN_FILE)
    list(APPEND kernel_args "-DCMAKE_TOOLCHAIN_FILE:FILEPATH=${CMAKE_TOOLCHAIN_FILE}")
endif()
if(ANDROID)
    foreach(var ANDROID_ABI ANDROID_PLATFORM ANDROID_STL CMAKE_ANDROID_ARCH_ABI CMAKE_SYSTEM_VERSION)
        if(DEFINED ${var})
            list(APPEND kernel_args "-D${var}=${${var}}")
        endif()
    endforeach()
endif()
if(FVM_OCCT_RELEASE_FLAGS)
    list(APPEND kernel_args "-DCMAKE_CXX_FLAGS_RELEASE:STRING=${FVM_OCCT_RELEASE_FLAGS}")
endif()
set(build_args)
if(FVM_OCCT_JOBS AND CMAKE_GENERATOR MATCHES "Makefiles")
    set(build_args BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> --config Release -- -j${FVM_OCCT_JOBS})
endif()
set(outputs)
file(MAKE_DIRECTORY "${FVM_OCCT_INSTALL_DIR}/include/opencascade")
foreach(kit IN LISTS kits)
    set(location "${FVM_OCCT_INSTALL_DIR}/lib/${CMAKE_SHARED_LIBRARY_PREFIX}${kit}${CMAKE_SHARED_LIBRARY_SUFFIX}")
    if(WIN32)
        set(location "${FVM_OCCT_INSTALL_DIR}/bin/${CMAKE_SHARED_LIBRARY_PREFIX}${kit}${CMAKE_SHARED_LIBRARY_SUFFIX}")
        set(implib "${FVM_OCCT_INSTALL_DIR}/lib/${CMAKE_IMPORT_LIBRARY_PREFIX}${kit}${CMAKE_IMPORT_LIBRARY_SUFFIX}")
        list(APPEND outputs "${implib}")
    endif()
    list(APPEND outputs "${location}")
    add_library(fvm_occt_${kit} SHARED IMPORTED)
    set_target_properties(fvm_occt_${kit} PROPERTIES IMPORTED_LOCATION "${location}")
    if(WIN32)
        set_target_properties(fvm_occt_${kit} PROPERTIES IMPORTED_IMPLIB "${implib}")
    endif()
    list(APPEND kernel_libraries fvm_occt_${kit})
endforeach()
ExternalProject_Add(fvm_occt_kernel
    SOURCE_DIR "${FVM_OCCT_SOURCE_DIR}"
    BINARY_DIR "${FVM_OCCT_BINARY_DIR}"
    INSTALL_DIR "${FVM_OCCT_INSTALL_DIR}"
    LIST_SEPARATOR "|"
    CMAKE_ARGS ${kernel_args}
    ${build_args}
    BUILD_BYPRODUCTS ${outputs}
    INSTALL_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> --config Release --target install
    BUILD_ALWAYS 1
    UPDATE_COMMAND "")
add_library(fvm_cad MODULE
    extension/cad_state.cpp extension/cad_profiles.cpp extension/cad_sweeps.cpp
    extension/cad_boolean.cpp extension/cad_mesh.cpp extension/cad_module.cpp
    extension/cad_curves.cpp extension/cad_transform.cpp extension/cad_rail_width.cpp)
add_dependencies(fvm_cad fvm_occt_kernel)
target_include_directories(fvm_cad PRIVATE "../../flashVM/include")
target_include_directories(fvm_cad SYSTEM PRIVATE "${FVM_OCCT_INSTALL_DIR}/include/opencascade")
target_link_libraries(fvm_cad PRIVATE ${kernel_libraries})
set_target_properties(fvm_cad PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES
    CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES
    BUILD_WITH_INSTALL_RPATH YES INSTALL_RPATH "${origin}")
if(WIN32)
    set(module_dir "${FVM_OCCT_INSTALL_DIR}/bin")
else()
    set(module_dir "${FVM_OCCT_INSTALL_DIR}/lib")
endif()
foreach(config "" _DEBUG _RELEASE _RELWITHDEBINFO _MINSIZEREL)
    set_target_properties(fvm_cad PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY${config} "${module_dir}"
        RUNTIME_OUTPUT_DIRECTORY${config} "${module_dir}")
endforeach()
