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

file(GLOB SCENARIO_DIRS LIST_DIRECTORIES true "${CMAKE_SOURCE_DIR}/tests/*")
foreach(SCENARIO_DIR ${SCENARIO_DIRS})
    if(IS_DIRECTORY "${SCENARIO_DIR}" AND EXISTS "${SCENARIO_DIR}/config.txt")
        get_filename_component(SCENARIO_NAME "${SCENARIO_DIR}" NAME)
        add_custom_target(${SCENARIO_NAME}
            COMMAND ${CMAKE_COMMAND} -E rm -rf "${CMAKE_SOURCE_DIR}/output"
            COMMAND $<TARGET_FILE:recorder> "${SCENARIO_DIR}"
            DEPENDS recorder
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            COMMENT "Running ${SCENARIO_NAME}"
        )
    endif()
endforeach()
