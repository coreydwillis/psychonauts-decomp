cmake_minimum_required(VERSION 3.16)
project(psychonauts_decomp LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Reconstructed Lua 4.0 runtime (510 matched functions, 23 C translation units)
file(GLOB PSYCHONAUTS_LUA_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/lua/*.c"
)

add_library(psychonauts_lua STATIC ${PSYCHONAUTS_LUA_SOURCES})
target_include_directories(psychonauts_lua PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/lua"
)
if(MSVC)
    target_compile_definitions(psychonauts_lua PUBLIC _CRT_SECURE_NO_WARNINGS)
endif()
if(UNIX)
    target_link_libraries(psychonauts_lua PUBLIC m)
endif()

# Portable 64-bit-clean subset of reconstructed engine C++ modules (#16, #17, #74)
add_library(psychonauts_core STATIC
    src/game/buffered_file.cpp
    src/game/color.cpp
    src/game/diagnostic.cpp
    src/game/eigen.cpp
    src/game/file_manager.cpp
    src/game/file_memory.cpp
    src/game/geometry.cpp
    src/game/resource_array.cpp
    src/game/resource_cache.cpp
    src/game/resource_node.cpp
    src/game/resource_stream.cpp
    src/game/script_state.cpp
    src/game/triangle.cpp
    src/game/vector3.cpp
    src/platform/d3dx9_math_compat.cpp
    src/platform/psycoop_hooks.cpp
)
target_include_directories(psychonauts_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/platform"
)
target_link_libraries(psychonauts_core PUBLIC psychonauts_lua)

enable_testing()

add_executable(native_synthetic_harness
    tests/native_synthetic_harness.cpp
)
target_link_libraries(native_synthetic_harness PRIVATE psychonauts_core)

add_test(NAME native_synthetic_harness COMMAND native_synthetic_harness)

# Built with the files it tests, because they need functions that are not rebuilt yet.
add_executable(animation_load_test
    tests/animation_load_test.cpp
    src/game/animation_load.cpp
    src/game/animation_stub.cpp
    src/game/mem_stream.cpp
)
target_link_libraries(animation_load_test PRIVATE psychonauts_core)
add_test(NAME animation_load_test COMMAND animation_load_test)

set(PSYCOOPDX_SOURCE_DIR "" CACHE PATH "Optional PsyCoopDX checkout for adapter integration tests")
if(PSYCOOPDX_SOURCE_DIR)
    add_executable(psycoop_adapter_test tests/psycoop_adapter_test.cpp)
    target_include_directories(psycoop_adapter_test PRIVATE "${PSYCOOPDX_SOURCE_DIR}/src")
    target_compile_features(psycoop_adapter_test PRIVATE cxx_std_17)
    target_link_libraries(psycoop_adapter_test PRIVATE psychonauts_core)
    add_test(NAME psycoop_adapter_test COMMAND psycoop_adapter_test)
endif()
