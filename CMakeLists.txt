cmake_minimum_required(VERSION 4.5.1)

project(spsc_fifo LANGUAGES CXX VERSION 0.0.1)

add_subdirectory(include)
add_subdirectory(consumer)
add_subdirectory(producer)

include(CTest)
add_subdirectory(test)

set(EXPORT_COMPILE_COMMANDS true)
