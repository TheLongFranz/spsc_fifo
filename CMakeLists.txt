cmake_minimum_required(VERSION 4.5.1)

project(spsc_fifo LANGUAGES CXX VERSION 0.0.1)

add_subdirectory(include)
add_subdirectory(consumer)
add_subdirectory(producer)

option(BUILD_FIFO_TESTS "build tests" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_FIFO_BENCHMARKS "build benchmarks" OFF)

if(BUILD_FIFO_TESTS OR BUILD_FIFO_BENCHMARKS)
    include(CTest)
    include(FetchContent)

    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2
        GIT_TAG v3.16.1
        GIT_SHALLOW TRUE
        SYSTEM
    )
    FetchContent_MakeAvailable(Catch2)
    set_target_properties(Catch2 Catch2WithMain PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

if(BUILD_FIFO_TESTS)
    add_subdirectory(test)
endif()

if(BUILD_FIFO_BENCHMARKS)
    add_subdirectory(bench)
endif()

set(EXPORT_COMPILE_COMMANDS true)
