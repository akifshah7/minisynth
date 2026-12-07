cmake_minimum_required(VERSION 3.20)
project(minisynth VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra)

add_library(minisynth_core STATIC src/cli.cpp src/measure.cpp src/wav.cpp)
target_include_directories(minisynth_core PUBLIC src)

add_executable(minisynth src/main.cpp)
target_link_libraries(minisynth PRIVATE minisynth_core)

enable_testing()

add_executable(test_wav tests/test_wav.cpp)
target_link_libraries(test_wav PRIVATE minisynth_core)
target_compile_definitions(test_wav PRIVATE SCRATCH_DIR="${CMAKE_SOURCE_DIR}/scratch")
add_test(NAME wav COMMAND test_wav)

add_executable(test_measure tests/test_measure.cpp)
target_link_libraries(test_measure PRIVATE minisynth_core)
add_test(NAME measure COMMAND test_measure)

add_executable(test_cli tests/test_cli.cpp)
target_link_libraries(test_cli PRIVATE minisynth_core)
target_compile_definitions(test_cli PRIVATE SCRATCH_DIR="${CMAKE_SOURCE_DIR}/scratch")
add_test(NAME cli COMMAND test_cli)
