set(FIFO_TEST_NAME fifo_test)

add_executable(${FIFO_TEST_NAME} src/fifo_test.cpp)

find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
    include(FetchContent)

    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2
        GIT_TAG v3.9.1
        SYSTEM
    )
    FetchContent_MakeAvailable(Catch2)
endif()
include(Catch)

target_compile_features(${FIFO_TEST_NAME} PRIVATE cxx_std_26)

target_link_libraries(${FIFO_TEST_NAME} PRIVATE Catch2::Catch2WithMain)
target_link_libraries(${FIFO_TEST_NAME} PRIVATE spsc_fifo::spsc_fifo)

catch_discover_tests(${FIFO_TEST_NAME} DISCOVERY_MODE PRE_TEST)
