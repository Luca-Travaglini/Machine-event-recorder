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

add_custom_target(scenario_a
    COMMAND $<TARGET_FILE:recorder>
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/scenarios/scenario_a
            ${CMAKE_CURRENT_SOURCE_DIR}/output/scenario_a
    DEPENDS recorder
    COMMENT "Running Scenario A (overlapping windows with slow writer)"
)

add_custom_target(scenario_b
    COMMAND $<TARGET_FILE:recorder>
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/scenarios/scenario_b
            ${CMAKE_CURRENT_SOURCE_DIR}/output/scenario_b
    DEPENDS recorder
    COMMENT "Running Scenario B (start and end-of-signal truncation)"
)

add_custom_target(scenario_c
    COMMAND $<TARGET_FILE:recorder>
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/scenarios/scenario_c
            ${CMAKE_CURRENT_SOURCE_DIR}/output/scenario_c
    DEPENDS recorder
    COMMENT "Running Scenario C (no alarms)"
)

add_custom_target(scenarios
    DEPENDS scenario_a scenario_b scenario_c
)
