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

# SDL builds without a sound driver, and doesn't say so, when it can't find one.
if(NOT APPLE)
    set(SOUND_DRIVERS "")
    foreach(name PULSEAUDIO PIPEWIRE ALSA JACK SNDIO)
        get_directory_property(found DIRECTORY "${sdl3_SOURCE_DIR}" DEFINITION SDL_AUDIO_DRIVER_${name})
        string(APPEND SOUND_DRIVERS "${found}")
    endforeach()
    if(NOT SOUND_DRIVERS)
        message(WARNING "The game will be silent. For sound, install pkg-config and the PulseAudio headers "
            "(libpulse-dev on Debian and Ubuntu), then build again.")
    endif()
endif()

# The decoder for the game's music. Only the decoding half is built, so its own build files aren't used.
FetchContent_Declare(ogg SOURCE_SUBDIR none
    URL https://github.com/xiph/ogg/releases/download/v1.3.6/libogg-1.3.6.tar.gz
    URL_HASH SHA256=83e6704730683d004d20e21b8f7f55dcb3383cdf84c0daedf30bde175f774638)
FetchContent_Declare(vorbis SOURCE_SUBDIR none
    URL https://github.com/xiph/vorbis/releases/download/v1.3.7/libvorbis-1.3.7.tar.gz
    URL_HASH SHA256=0e982409a9c3fc82ee06e08205b1355e5c6aa4c36bca58146ef399621b0ce5ab)
FetchContent_MakeAvailable(ogg vorbis)
set(OGG_TYPES "${CMAKE_CURRENT_BINARY_DIR}/ogg_types")
file(WRITE "${OGG_TYPES}/ogg/config_types.h" "#include <stdint.h>
typedef int16_t ogg_int16_t;
typedef uint16_t ogg_uint16_t;
typedef int32_t ogg_int32_t;
typedef uint32_t ogg_uint32_t;
typedef int64_t ogg_int64_t;
typedef uint64_t ogg_uint64_t;
")
set(VORBIS_SOURCES "${ogg_SOURCE_DIR}/src/bitwise.c" "${ogg_SOURCE_DIR}/src/framing.c")
foreach(name analysis bitrate block codebook envelope floor0 floor1 info lookup lpc lsp mapping0 mdct psy registry res0
        sharedbook smallft synthesis vorbisfile window)
    list(APPEND VORBIS_SOURCES "${vorbis_SOURCE_DIR}/lib/${name}.c")
endforeach()
add_library(vorbis_decoder STATIC ${VORBIS_SOURCES})
target_include_directories(vorbis_decoder SYSTEM PUBLIC "${ogg_SOURCE_DIR}/include" "${vorbis_SOURCE_DIR}/include" "${OGG_TYPES}")
target_compile_options(vorbis_decoder PRIVATE -w)

find_package(Threads REQUIRED)
set(R "${CMAKE_CURRENT_SOURCE_DIR}/runtime")

# Everything but the translated program and what only makes sense with it.
add_library(runtime STATIC
    "${R}/bink.c" "${R}/crt.c" "${R}/d3d9.c" "${R}/d3dx_math.cpp" "${R}/gpu_sdl.c" "${R}/input.c" "${R}/kernel.c" "${R}/misc.c"
    "${R}/modules.c" "${R}/music.c" "${R}/paths.c" "${R}/plugin.c" "${R}/runtime.c" "${R}/shader.c" "${R}/sound.c" "${R}/sound_sdl.c" "${R}/user.c"
    "${R}/video.c" "${R}/window_sdl.c"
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
target_link_libraries(runtime PUBLIC SDL3::SDL3-static vorbis_decoder Threads::Threads m ${CMAKE_DL_LIBS})
if(NOT APPLE)
    find_library(SHADERC NAMES shaderc shaderc_shared REQUIRED)
    target_link_libraries(runtime PUBLIC ${SHADERC})
endif()

enable_testing()
foreach(test stacks video sound drawing)
    add_executable(test_${test} tests/test_${test}.c)
    target_link_libraries(test_${test} runtime)
    add_test(NAME ${test} COMMAND test_${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()

add_library(example_plugin MODULE tests/example_plugin.c)
target_include_directories(example_plugin PRIVATE "${R}")
add_executable(test_plugin tests/test_plugin.c)
target_link_libraries(test_plugin runtime)
add_test(NAME plugin COMMAND test_plugin)
set_tests_properties(plugin PROPERTIES TIMEOUT 120 ENVIRONMENT "RECOMP_PLUGIN=$<TARGET_FILE:example_plugin>")

if(EXISTS "${GUEST_DIR}/guest.cmake")
    include("${GUEST_DIR}/guest.cmake")
    add_library(guest OBJECT ${GUEST_SOURCES})
    target_link_libraries(guest PRIVATE runtime)
    target_compile_options(guest PRIVATE -w -O1)
    add_executable(psychonauts "${R}/main.c" "${R}/native.c" $<TARGET_OBJECTS:guest>)
    target_include_directories(psychonauts PRIVATE "${GUEST_DIR}")
    target_link_libraries(psychonauts runtime)
endif()
