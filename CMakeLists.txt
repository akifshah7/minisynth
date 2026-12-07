cmake_minimum_required(VERSION 3.20)
project(minisynth VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra)

add_library(minisynth_core STATIC src/cli.cpp src/envelope.cpp src/measure.cpp src/note.cpp src/number.cpp src/oscillator.cpp src/render.cpp src/tone.cpp src/tune.cpp src/wav.cpp)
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

add_executable(test_envelope tests/test_envelope.cpp)
target_link_libraries(test_envelope PRIVATE minisynth_core)
add_test(NAME envelope COMMAND test_envelope)

add_executable(test_note tests/test_note.cpp)
target_link_libraries(test_note PRIVATE minisynth_core)
add_test(NAME note COMMAND test_note)

add_executable(test_oscillator tests/test_oscillator.cpp)
target_link_libraries(test_oscillator PRIVATE minisynth_core)
add_test(NAME oscillator COMMAND test_oscillator)

add_executable(test_tune tests/test_tune.cpp)
target_link_libraries(test_tune PRIVATE minisynth_core)
add_test(NAME tune COMMAND test_tune)

add_executable(test_cli tests/test_cli.cpp)
target_link_libraries(test_cli PRIVATE minisynth_core)
target_compile_definitions(test_cli PRIVATE SCRATCH_DIR="${CMAKE_SOURCE_DIR}/scratch"
                                            TUNES_DIR="${CMAKE_SOURCE_DIR}/tunes")
add_test(NAME cli COMMAND test_cli)
