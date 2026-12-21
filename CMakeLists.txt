cmake_minimum_required(VERSION 3.16)

project(machine_event_recorder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(recorder_core STATIC
    src/ConfigLoader.cpp
    src/CircularBuffer.cpp
    src/CaptureQueue.cpp
    src/EventLogger.cpp
    src/Sampler.cpp
    src/Detector.cpp
    src/Writer.cpp
)

target_include_directories(recorder_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(recorder_core PUBLIC
    Threads::Threads
)

target_compile_options(recorder_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(recorder
    app/main.cpp
)

target_link_libraries(recorder PRIVATE
    recorder_core
)

target_compile_options(recorder PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

enable_testing()

add_executable(test_circular_buffer
    tests/unit/test_circular_buffer.cpp
)

target_link_libraries(test_circular_buffer PRIVATE
    recorder_core
)

target_compile_options(test_circular_buffer PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_test(NAME CircularBufferTests COMMAND test_circular_buffer)

add_executable(test_capture_queue
    tests/unit/test_capture_queue.cpp
)

target_link_libraries(test_capture_queue PRIVATE
    recorder_core
)

target_compile_options(test_capture_queue PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_test(NAME CaptureQueueTests COMMAND test_capture_queue)

add_executable(test_detector
    tests/unit/test_detector.cpp
)

target_link_libraries(test_detector PRIVATE
    recorder_core
)

target_compile_options(test_detector PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_test(NAME DetectorTests COMMAND test_detector)
