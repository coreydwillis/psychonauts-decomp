cmake_minimum_required(VERSION 3.16)
project(psychonauts_decomp LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Reconstructed Lua 4.0 runtime (510 matched functions, 23 C translation units)
file(GLOB PSYCHONAUTS_LUA_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/lua/*.c"
)

# The opcode table in lcode.c ends before the four opcodes that Double Fine added, so calls
# past 31 locals get the stack size wrong. The game has these rows. src/lua is DrDecki's and
# stays as it is, so the build adds them to a copy of the file, until DrDecki's has them too.
set(PSYCHONAUTS_LCODE "${CMAKE_CURRENT_SOURCE_DIR}/src/lua/lcode.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PSYCHONAUTS_LCODE}")
file(READ "${PSYCHONAUTS_LCODE}" PSYCHONAUTS_LCODE_TEXT)
if(NOT PSYCHONAUTS_LCODE_TEXT MATCHES "OP_CLOSUREX [*]/")
    string(REGEX REPLACE "{iAB, VD, 0}([ \t]*/[*] OP_CLOSURE [*]/)"
        "{iAB, VD, 0},\\1\n  {iU, 0, 0}, /* OP_EXTARG */\n  {iS, 0, 0}, /* OP_EXTARGS */\n  {iAB, 0, 0}, /* OP_CALLX */\n  {iU, VD, 0} /* OP_CLOSUREX */"
        PSYCHONAUTS_LCODE_FIXED "${PSYCHONAUTS_LCODE_TEXT}")
    if(PSYCHONAUTS_LCODE_FIXED STREQUAL PSYCHONAUTS_LCODE_TEXT)
        message(FATAL_ERROR "The end of the opcode table in src/lua/lcode.c looks different now, please check the lines above this message in CMakeLists.txt")
    endif()
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/lcode.c.new" "${PSYCHONAUTS_LCODE_FIXED}")
    configure_file("${CMAKE_CURRENT_BINARY_DIR}/lcode.c.new" "${CMAKE_CURRENT_BINARY_DIR}/lcode.c" COPYONLY)
    list(REMOVE_ITEM PSYCHONAUTS_LUA_SOURCES "${PSYCHONAUTS_LCODE}")
    list(APPEND PSYCHONAUTS_LUA_SOURCES "${CMAKE_CURRENT_BINARY_DIR}/lcode.c")
endif()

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

# Portable 64-bit-clean subset of reconstructed engine C++ modules
add_library(psychonauts_core STATIC
    src/game_extra/buffered_file.cpp
    src/game_extra/color.cpp
    src/game_extra/diagnostic.cpp
    src/game_extra/eigen.cpp
    src/game_extra/file_manager.cpp
    src/game_extra/file_memory.cpp
    src/game_extra/geometry.cpp
    src/game_extra/resource_array.cpp
    src/game_extra/resource_cache.cpp
    src/game_extra/resource_node.cpp
    src/game_extra/resource_stream.cpp
    src/game_extra/script_state.cpp
    src/game_extra/triangle.cpp
    src/game_extra/vector3.cpp
    src/platform/d3dx9_math_compat.cpp
    src/platform/psycoop_hooks.cpp
)
target_include_directories(psychonauts_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game_extra"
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
    src/game_extra/animation_load.cpp
    src/game_extra/animation_stub.cpp
    src/game_extra/mem_stream.cpp
)
target_link_libraries(animation_load_test PRIVATE psychonauts_core)
add_test(NAME animation_load_test COMMAND animation_load_test)

set(BRAIN_TUMBLER_SOURCE_DIR "" CACHE PATH "Optional Brain Tumbler checkout, to test its adapter with src/platform/psycoop_hooks.cpp")
if(BRAIN_TUMBLER_SOURCE_DIR)
    add_executable(psycoop_adapter_test tests/psycoop_adapter_test.cpp)
    target_include_directories(psycoop_adapter_test PRIVATE "${BRAIN_TUMBLER_SOURCE_DIR}/src")
    target_compile_features(psycoop_adapter_test PRIVATE cxx_std_17)
    # Its headers need a version, any will do here.
    target_compile_definitions(psycoop_adapter_test PRIVATE BRAIN_TUMBLER_VERSION="test")
    target_link_libraries(psycoop_adapter_test PRIVATE psychonauts_core)
    add_test(NAME psycoop_adapter_test COMMAND psycoop_adapter_test)
endif()
