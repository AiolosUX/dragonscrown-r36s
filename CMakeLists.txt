# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.13)
project(dcrt C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wno-unused-parameter)

find_package(ZLIB REQUIRED)

# Portable reader + NID names: builds on any host.
add_library(vitaelf STATIC src/vita_elf.c src/nid_lookup.c src/nid_db.c
                    src/reloc.c)
target_include_directories(vitaelf PUBLIC src)
target_link_libraries(vitaelf PUBLIC ZLIB::ZLIB)

add_executable(vita-inspect tools/vita_inspect.c)
target_link_libraries(vita-inspect PRIVATE vitaelf)

# The runtime itself runs Vita ARMv7 code natively, so it only builds for
# 32-bit ARM hard-float (armhf). Use cmake/armhf-toolchain.cmake to cross build.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm|armv7.*|armhf)$")
  add_executable(dcrt src/main.c src/loader.c src/hle.c src/hle_kernel.c
                      src/hle_libc.c src/hle_io.c src/hle_misc.c
                     src/hle_ngs.c src/hle_gxm.c src/hle_net.c src/thunk.S)
  target_compile_options(dcrt PRIVATE -marm)
  find_package(Threads REQUIRED)
  target_link_libraries(dcrt PRIVATE vitaelf Threads::Threads m)
else()
  message(STATUS "Not an armhf target: building vita-inspect only")
endif()

enable_testing()
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME synthetic
           COMMAND ${CMAKE_COMMAND} -E env
                   BUILD_DIR=${CMAKE_BINARY_DIR}
                   sh ${CMAKE_SOURCE_DIR}/tests/run_synthetic.sh)
endif()
