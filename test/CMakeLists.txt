set(FIFO_TEST_NAME ${PROJECT_NAME}-test)

add_executable(${FIFO_TEST_NAME}
    fifo_test.cpp
    memory_test.cpp
)

target_compile_features(${FIFO_TEST_NAME} PRIVATE cxx_std_26)

target_link_libraries(${FIFO_TEST_NAME} PRIVATE Catch2::Catch2WithMain)
target_link_libraries(${FIFO_TEST_NAME} PRIVATE spsc_fifo::spsc_fifo)

include(Catch)
catch_discover_tests(${FIFO_TEST_NAME} DISCOVERY_MODE PRE_TEST)
