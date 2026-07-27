cmake_minimum_required(VERSION 3.24)

project(SpongeBobIntelWaterFix VERSION 1.0.0 LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "This project requires 64-bit Microsoft Visual C++.")
endif()

enable_language(ASM_MASM)

add_library(intel_water_fix SHARED
    src/intel_water_fix.cpp
    include/intel_water_fix_api.h
)
add_library(intel_water_fix_d3d11 SHARED
    src/d3d11_proxy.cpp
    src/d3d11_proxy_x64.asm
    src/d3d11_proxy.def
    include/intel_water_fix_api.h
)
add_library(intel_water_fix_dxgi SHARED
    src/dxgi_proxy.cpp
    src/dxgi_proxy_x64.asm
    src/dxgi_proxy.def
    include/intel_water_fix_api.h
)

foreach(target
        intel_water_fix
        intel_water_fix_d3d11
        intel_water_fix_dxgi)
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_compile_definitions(${target} PRIVATE
        UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
    )
    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/W4;/permissive-;/EHsc;/utf-8>
    )
    set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY
        "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endforeach()

target_link_libraries(intel_water_fix_d3d11 PRIVATE intel_water_fix)
target_link_libraries(intel_water_fix_dxgi PRIVATE intel_water_fix)

set_target_properties(intel_water_fix PROPERTIES
    OUTPUT_NAME intel_water_fix
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/import/helper/$<CONFIG>"
)
set_target_properties(intel_water_fix_d3d11 PROPERTIES
    OUTPUT_NAME d3d11
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/import/d3d11/$<CONFIG>"
)
set_target_properties(intel_water_fix_dxgi PROPERTIES
    OUTPUT_NAME dxgi
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/import/dxgi/$<CONFIG>"
)

add_executable(intel_water_fix_smoke src/intel_water_fix_smoke.cpp)
target_compile_features(intel_water_fix_smoke PRIVATE cxx_std_17)
target_compile_definitions(intel_water_fix_smoke PRIVATE
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
)
target_compile_options(intel_water_fix_smoke PRIVATE
    /W4 /permissive- /EHsc /utf-8
)
set_property(TARGET intel_water_fix_smoke PROPERTY MSVC_RUNTIME_LIBRARY
    "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_link_libraries(intel_water_fix_smoke PRIVATE d3d11.lib dxgi.lib)
add_dependencies(
    intel_water_fix_smoke
    intel_water_fix_d3d11 intel_water_fix_dxgi
)
set_target_properties(intel_water_fix_smoke PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/smoke/$<CONFIG>"
)
add_custom_command(TARGET intel_water_fix_smoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:intel_water_fix>
        $<TARGET_FILE_DIR:intel_water_fix_smoke>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:intel_water_fix_d3d11>
        $<TARGET_FILE_DIR:intel_water_fix_smoke>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:intel_water_fix_dxgi>
        $<TARGET_FILE_DIR:intel_water_fix_smoke>
)

install(TARGETS
    intel_water_fix
    intel_water_fix_d3d11
    intel_water_fix_dxgi
    RUNTIME DESTINATION .
)
