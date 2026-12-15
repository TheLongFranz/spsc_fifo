set(FIFO_BENCH_NAME ${PROJECT_NAME}-bench)

add_executable(${FIFO_BENCH_NAME} fifo_bench.cpp)

target_compile_features(${FIFO_BENCH_NAME} PRIVATE cxx_std_26)

target_link_libraries(${FIFO_BENCH_NAME} PRIVATE Catch2::Catch2WithMain)
target_link_libraries(${FIFO_BENCH_NAME} PRIVATE spsc_fifo::spsc_fifo)

include(Catch)
catch_discover_tests(${FIFO_BENCH_NAME} DISCOVERY_MODE PRE_TEST)
