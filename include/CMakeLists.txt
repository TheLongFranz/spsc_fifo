cmake_minimum_required(VERSION 4.5.1)

add_library(spsc_fifo_spsc_fifo STATIC)
add_library(spsc_fifo::spsc_fifo ALIAS spsc_fifo_spsc_fifo)

target_sources(spsc_fifo::spsc_fifo
    PUBLIC
    FILE_SET CXX_MODULES
    FILES
    spsc_fifo.cppm
    virtual_memory.cppm
    )

target_compile_features(spsc_fifo::spsc_fifo PUBLIC cxx_std_26)
