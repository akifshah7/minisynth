cmake_minimum_required(VERSION 3.20)
project(minisynth VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# With no build type CMake gives the compiler no optimisation flag at all,
# and a render takes five times as long. -DCMAKE_BUILD_TYPE=Debug still
# gives a build for a debugger.
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

add_compile_options(-Wall -Wextra)

add_library(minisynth_core STATIC src/cli.cpp src/delay.cpp src/engine.cpp src/envelope.cpp src/filter.cpp src/measure.cpp src/note.cpp src/number.cpp src/oscillator.cpp src/render.cpp src/reverb.cpp src/roll.cpp src/tone.cpp src/tune.cpp src/wav.cpp)
target_include_directories(minisynth_core PUBLIC src)
# The version the program prints is the one this file gives the project.
set_source_files_properties(src/cli.cpp PROPERTIES COMPILE_DEFINITIONS MINISYNTH_VERSION="${PROJECT_VERSION}")

# The window is the only part that uses SDL, so everything else can be built
# and tested without it.
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
add_library(minisynth_window STATIC src/window.cpp)
target_link_libraries(minisynth_window PUBLIC minisynth_core PRIVATE PkgConfig::SDL2)

add_executable(minisynth src/main.cpp)
target_link_libraries(minisynth PRIVATE minisynth_core minisynth_window)

enable_testing()

add_executable(test_wav tests/test_wav.cpp)
target_link_libraries(test_wav PRIVATE minisynth_core)
target_compile_definitions(test_wav PRIVATE SCRATCH_DIR="${CMAKE_SOURCE_DIR}/scratch")
add_test(NAME wav COMMAND test_wav)

add_executable(test_measure tests/test_measure.cpp)
target_link_libraries(test_measure PRIVATE minisynth_core)
add_test(NAME measure COMMAND test_measure)

add_executable(test_delay tests/test_delay.cpp)
target_link_libraries(test_delay PRIVATE minisynth_core)
add_test(NAME delay COMMAND test_delay)

add_executable(test_envelope tests/test_envelope.cpp)
target_link_libraries(test_envelope PRIVATE minisynth_core)
add_test(NAME envelope COMMAND test_envelope)

add_executable(test_filter tests/test_filter.cpp)
target_link_libraries(test_filter PRIVATE minisynth_core)
add_test(NAME filter COMMAND test_filter)

add_executable(test_note tests/test_note.cpp)
target_link_libraries(test_note PRIVATE minisynth_core)
add_test(NAME note COMMAND test_note)

add_executable(test_oscillator tests/test_oscillator.cpp)
target_link_libraries(test_oscillator PRIVATE minisynth_core)
add_test(NAME oscillator COMMAND test_oscillator)

add_executable(test_reverb tests/test_reverb.cpp)
target_link_libraries(test_reverb PRIVATE minisynth_core)
add_test(NAME reverb COMMAND test_reverb)

add_executable(test_tune tests/test_tune.cpp)
target_link_libraries(test_tune PRIVATE minisynth_core)
add_test(NAME tune COMMAND test_tune)

add_executable(test_engine tests/test_engine.cpp)
target_link_libraries(test_engine PRIVATE minisynth_core)
target_compile_definitions(test_engine PRIVATE TUNES_DIR="${CMAKE_SOURCE_DIR}/tunes")
add_test(NAME engine COMMAND test_engine)

add_executable(test_roll tests/test_roll.cpp)
target_link_libraries(test_roll PRIVATE minisynth_core)
add_test(NAME roll COMMAND test_roll)

add_executable(test_window tests/test_window.cpp)
target_link_libraries(test_window PRIVATE minisynth_window PkgConfig::SDL2)
add_test(NAME window COMMAND test_window)
# A window that fails to close would wait for ever.
set_tests_properties(window PROPERTIES TIMEOUT 60)

add_executable(test_cli tests/test_cli.cpp)
target_link_libraries(test_cli PRIVATE minisynth_core)
target_compile_definitions(test_cli PRIVATE SCRATCH_DIR="${CMAKE_SOURCE_DIR}/scratch"
                                            TUNES_DIR="${CMAKE_SOURCE_DIR}/tunes"
                                            MINISYNTH_VERSION="${PROJECT_VERSION}")
add_test(NAME cli COMMAND test_cli)
