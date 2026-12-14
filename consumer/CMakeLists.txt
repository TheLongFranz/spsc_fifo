cmake_minimum_required(VERSION 4.5.1)

set(CONSUMER_TARGET_NAME ${PROJECT_NAME}-consumer)

add_executable(${CONSUMER_TARGET_NAME} src/consumer.cpp)

target_compile_features(${CONSUMER_TARGET_NAME} PUBLIC cxx_std_26)

target_link_libraries(${CONSUMER_TARGET_NAME} PUBLIC spsc_fifo::spsc_fifo)
