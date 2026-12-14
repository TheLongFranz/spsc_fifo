cmake_minimum_required(VERSION 4.5.1)

set(PRODUCER_TARGET_NAME ${PROJECT_NAME}-producer)

add_executable(${PRODUCER_TARGET_NAME} src/producer.cpp)

target_compile_features(${PRODUCER_TARGET_NAME} PUBLIC cxx_std_26)

target_link_libraries(${PRODUCER_TARGET_NAME} PUBLIC spsc_fifo::spsc_fifo)
