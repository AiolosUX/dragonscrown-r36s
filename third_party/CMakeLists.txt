# SPDX-License-Identifier: GPL-2.0-or-later
# Shader translation: Vita3K's GXP recompiler (vendored subset in vita3k/,
# see vita3k/README.md) on top of glslang's SPIR-V builder and SPIRV-Cross.

set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
set(ENABLE_SPVREMAPPER OFF CACHE BOOL "" FORCE)
add_subdirectory(glslang EXCLUDE_FROM_ALL)

set(SPIRV_CROSS_CLI OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_HLSL OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_MSL OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_CPP OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_REFLECT OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_C_API OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_ENABLE_UTIL OFF CACHE BOOL "" FORCE)
set(SPIRV_CROSS_SKIP_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory(SPIRV-Cross EXCLUDE_FROM_ALL)

add_subdirectory(fmt EXCLUDE_FROM_ALL)

file(GLOB VITA3K_SHADER_SOURCES
     ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/shader/src/*.cpp
     ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/shader/src/translator/*.cpp)
add_library(vita3k_shader STATIC ${VITA3K_SHADER_SOURCES}
            ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/gxm/src/gxp.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/gxm/src/color.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/gxm/src/textures.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/gxm/src/attributes.cpp)
set_target_properties(vita3k_shader PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)
target_include_directories(vita3k_shader PUBLIC
  ${CMAKE_SOURCE_DIR}/src/vita3k_shim
  ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/shader/include
  ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/gxm/include
  ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/features/include
  ${CMAKE_CURRENT_SOURCE_DIR}/vita3k/util/include)
target_compile_options(vita3k_shader PRIVATE -w -include cassert)
# Take Vita3K's Android (OpenGL ES) code paths; the GLSL ES version is
# configurable because Panfrost on Mali-G31 tops out at ES 3.1.
set(DCRT_GLSL_ES_VERSION 310 CACHE STRING "GLSL ES version of translated shaders")
target_compile_definitions(vita3k_shader PRIVATE DCRT_GLES=1
                           DCRT_GLSL_ES_VERSION=${DCRT_GLSL_ES_VERSION})
target_link_libraries(vita3k_shader PUBLIC fmt::fmt)
target_link_libraries(vita3k_shader PRIVATE SPIRV spirv-cross-glsl)

add_library(gxp_glsl STATIC ${CMAKE_SOURCE_DIR}/src/shader/gxp_glsl.cpp)
set_target_properties(gxp_glsl PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)
target_include_directories(gxp_glsl PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(gxp_glsl PRIVATE vita3k_shader)

add_executable(gxpconv ${CMAKE_SOURCE_DIR}/tools/gxpconv.cpp)
set_target_properties(gxpconv PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)
target_link_libraries(gxpconv PRIVATE gxp_glsl glslang glslang-default-resource-limits)
