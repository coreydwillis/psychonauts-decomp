# Builds the translated program and tests for the runtime.
#   cmake -S recomp -B build/recomp/out && cmake --build build/recomp/out -j
# Without translated code in GUEST_DIR only the tests are built.
cmake_minimum_required(VERSION 3.16)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
project(psychonauts_recomp LANGUAGES C CXX)

if(NOT UNIX)
    message(FATAL_ERROR "The runtime needs macOS or Linux.")
endif()
if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang" AND CMAKE_C_COMPILER_VERSION VERSION_LESS 15)
    message(FATAL_ERROR "Use Clang, or GCC 15 or later: older ones can't guarantee tail calls.")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 11)
set(GUEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../build/recomp/guest" CACHE PATH "Output of translate.py")
option(RECOMP_CHECK "Verify return addresses and keep recent functions for crash messages" ON)

include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.8/SDL3-3.4.8.tar.gz
    URL_HASH SHA256=e9fff7467fb60f037e6708da18b25560649e4c63edc2a69bb871b960d9cbfbba)
FetchContent_MakeAvailable(SDL3)

find_package(Threads REQUIRED)
set(R "${CMAKE_CURRENT_SOURCE_DIR}/runtime")

# Everything but the translated program and what only makes sense with it.
add_library(runtime STATIC
    "${R}/crt.c" "${R}/d3d9.c" "${R}/d3dx_math.cpp" "${R}/gpu_sdl.c" "${R}/input.c" "${R}/kernel.c" "${R}/misc.c"
    "${R}/paths.c" "${R}/runtime.c" "${R}/shader.c" "${R}/user.c" "${R}/window_sdl.c"
    ../src/platform/d3dx9_math_compat.cpp)
target_include_directories(runtime PUBLIC "${R}")
target_compile_options(runtime PUBLIC -fno-strict-aliasing PRIVATE $<$<COMPILE_LANGUAGE:C>:-Wall -Wextra -Wno-unused-parameter>)
# glibc's checked longjmp refuses to move between stacks.
target_compile_options(runtime PUBLIC -U_FORTIFY_SOURCE)
if(NOT APPLE)
    target_compile_definitions(runtime PUBLIC _GNU_SOURCE)
endif()
if(RECOMP_CHECK)
    target_compile_definitions(runtime PUBLIC RC_CHECK)
endif()
target_link_libraries(runtime PUBLIC SDL3::SDL3-static Threads::Threads m)
if(NOT APPLE)
    find_library(SHADERC NAMES shaderc shaderc_shared REQUIRED)
    target_link_libraries(runtime PUBLIC ${SHADERC})
endif()

enable_testing()
foreach(test stacks video drawing)
    add_executable(test_${test} tests/test_${test}.c)
    target_link_libraries(test_${test} runtime)
    add_test(NAME ${test} COMMAND test_${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()

if(EXISTS "${GUEST_DIR}/guest.cmake")
    include("${GUEST_DIR}/guest.cmake")
    add_library(guest OBJECT ${GUEST_SOURCES})
    target_link_libraries(guest PRIVATE runtime)
    target_compile_options(guest PRIVATE -w -O1)
    add_executable(psychonauts "${R}/main.c" "${R}/native.c" $<TARGET_OBJECTS:guest>)
    target_include_directories(psychonauts PRIVATE "${GUEST_DIR}")
    target_link_libraries(psychonauts runtime)
endif()
