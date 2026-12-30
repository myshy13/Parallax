cmake_minimum_required(VERSION 3.20)
project(parallax LANGUAGES C CXX)

set(name "parallax")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "" FORCE)
endif()

FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)
# Keeps our warning flags from firing on raylib's headers.
set_target_properties(raylib PROPERTIES
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES $<TARGET_PROPERTY:raylib,INTERFACE_INCLUDE_DIRECTORIES>)

option(USE_GAMEPAD_INPUT "Use input_gamepad.cpp instead of the platform's input backend" OFF)
if(USE_GAMEPAD_INPUT)
    set(INPUT_BACKEND input_gamepad.cpp)
else()
    set(INPUT_BACKEND input_kbm.cpp)
endif()

file(GLOB_RECURSE sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

foreach(f input_kbm.cpp input_touch.cpp input_gamepad.cpp)
    if(NOT f STREQUAL INPUT_BACKEND)
        list(REMOVE_ITEM sources "${CMAKE_CURRENT_SOURCE_DIR}/src/Input/InputSources/${f}")
    endif()
endforeach()

# Only one platform file is built, and the other one is dropped.
if(EMSCRIPTEN)
    list(REMOVE_ITEM sources "${CMAKE_CURRENT_SOURCE_DIR}/src/Platform/native.cpp")
else()
    list(REMOVE_ITEM sources "${CMAKE_CURRENT_SOURCE_DIR}/src/Platform/web.cpp")
endif()

add_executable(${name} ${sources})
target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(${name} PRIVATE raylib)

# Optimisation comes from the build type: Release adds -O3 (MSVC /O2), Debug adds none.
if(MSVC)
    target_compile_options(${name} PRIVATE /W4)
else()
    target_compile_options(${name} PRIVATE -Wall -Wextra)
endif()

if(EMSCRIPTEN)
    target_compile_definitions(${name} PRIVATE GLSL_VERSION=100)
    set_target_properties(${name} PROPERTIES
        SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/dist)
    target_link_options(${name} PRIVATE
        -sUSE_GLFW=3
        "SHELL:--shell-file ${raylib_SOURCE_DIR}/src/minshell.html"
        "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/assets@/assets")
    # Files are packed at link time, so relink when one changes.
    file(GLOB_RECURSE resources CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/assets/*)
    set_target_properties(${name} PROPERTIES LINK_DEPENDS "${resources}")
else()
    target_compile_definitions(${name} PRIVATE GLSL_VERSION=330)
    # A custom target runs on every build, so asset edits get copied without a relink.
    add_custom_target(${name}_resources
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:${name}>/assets)
    add_dependencies(${name} ${name}_resources)
endif()

# ==== tests (native only, off by default) ==== #
option(BUILD_TESTS "Build the tests" OFF)
if(BUILD_TESTS AND NOT EMSCRIPTEN)
    enable_testing()
    add_executable(terrain_test
        tests/terrain/terrain_test.cpp
        src/Terrain/terrain.cpp
        src/Terrain/Noise/noise.cpp)
    target_include_directories(terrain_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(terrain_test PRIVATE raylib)
    if(MSVC)
        target_compile_options(terrain_test PRIVATE /W4)
    else()
        target_compile_options(terrain_test PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME terrain COMMAND terrain_test)

    add_executable(track_test
        tests/cutscene/track_test.cpp
        src/Cutscene/track.cpp)
    target_include_directories(track_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(track_test PRIVATE raylib)
    if(MSVC)
        target_compile_options(track_test PRIVATE /W4)
    else()
        target_compile_options(track_test PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME track COMMAND track_test)

    add_executable(shake_test
        tests/cutscene/shake_test.cpp
        src/Cutscene/cameraShake.cpp)
    target_include_directories(shake_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(shake_test PRIVATE raylib)
    if(MSVC)
        target_compile_options(shake_test PRIVATE /W4)
    else()
        target_compile_options(shake_test PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME shake COMMAND shake_test)

    add_executable(sharp_key_test
        tests/cutscene/sharp_key_test.cpp
        src/Cutscene/track.cpp)
    target_include_directories(sharp_key_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(sharp_key_test PRIVATE raylib)
    if(MSVC)
        target_compile_options(sharp_key_test PRIVATE /W4)
    else()
        target_compile_options(sharp_key_test PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME sharp_key COMMAND sharp_key_test)

    add_executable(ship_position_test tests/world/ship_position_test.cpp)
    target_include_directories(ship_position_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(ship_position_test PRIVATE raylib)
    if(MSVC)
        target_compile_options(ship_position_test PRIVATE /W4)
    else()
        target_compile_options(ship_position_test PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME ship_position COMMAND ship_position_test)

    # builds and runs every test
    add_custom_target(run_tests
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
            "$<$<BOOL:$<CONFIG>>:-C;$<CONFIG>>"  # no build type, no -C
        COMMAND_EXPAND_LISTS
        DEPENDS terrain_test track_test shake_test sharp_key_test
            ship_position_test
        USES_TERMINAL)
endif()
