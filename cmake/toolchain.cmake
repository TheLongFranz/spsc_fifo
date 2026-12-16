set(LLVM_MAJOR_VERSION 23)

list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES
    CMAKE_CXX_COMPILER
    CMAKE_CXX_CLANG_TIDY
)

if(DEFINED CMAKE_CXX_COMPILER)
    message(STATUS "Compilers already defined, skipping LLVM toolchain auto-detection")
    return()
endif()

# ─── Resolve LLVM_BIN_DIR per platform ────────────────────────────────────────
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    message(STATUS "Detected platform: macOS (${CMAKE_HOST_SYSTEM_PROCESSOR})")

    if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "arm64")
        set(_LLVM_HOMEBREW_PREFIX "/opt/homebrew")
    elseif(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "x86_64")
        set(_LLVM_HOMEBREW_PREFIX "/usr/local")
    else()
        message(WARNING "Unknown macOS architecture: ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    endif()

    if(_LLVM_HOMEBREW_PREFIX)
        file(GLOB _LLVM_CELLAR_DIRS "${_LLVM_HOMEBREW_PREFIX}/Cellar/llvm@${LLVM_MAJOR_VERSION}/*")
        if(NOT _LLVM_CELLAR_DIRS)
            # Couldn't find a specific @ version installed by homebrew, used the latest which is just in 'llvm'
            file(GLOB _LLVM_CELLAR_DIRS "${_LLVM_HOMEBREW_PREFIX}/Cellar/llvm/*")
        endif()

        file(GLOB LLVM_BIN_DIR ${_LLVM_CELLAR_DIRS}/bin)
        set(CMAKE_CXX_STDLIB_MODULES_JSON "${_LLVM_CELLAR_DIRS}/lib/c++/libc++.modules.json" CACHE FILEPATH "stdlib cxx modules")
    endif()

elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    message(STATUS "Detected platform: Linux")
    set(LLVM_BIN_DIR "/usr/lib/llvm-${LLVM_MAJOR_VERSION}/bin")
else()
    message(WARNING "Unsupported platform: ${CMAKE_HOST_SYSTEM_NAME}. Set CMAKE_C_COMPILER and CMAKE_CXX_COMPILER manually.")
endif()

# ─── Validate ─────────────────────────────────────────────────────────────────
if(NOT LLVM_BIN_DIR)
    message(FATAL_ERROR "Could not determine LLVM bin directory. Set LLVM_ROOT to override.")
endif()

# Allow full override via LLVM_ROOT cache variable
if(DEFINED LLVM_ROOT)
    set(LLVM_BIN_DIR "${LLVM_ROOT}/bin")
    message(STATUS "LLVM_ROOT override: ${LLVM_ROOT}")
endif()

if(NOT EXISTS "${LLVM_BIN_DIR}")
    message(FATAL_ERROR
        "LLVM ${LLVM_MAJOR_VERSION} bin directory not found: ${LLVM_BIN_DIR}\n"
        "Install LLVM ${LLVM_MAJOR_VERSION} or set LLVM_ROOT to its install prefix."
    )
endif()

message(STATUS "Using LLVM ${LLVM_MAJOR_VERSION} tools from: ${LLVM_BIN_DIR}")

# ─── Compilers ────────────────────────────────────────────────────────────────
set(CMAKE_CXX_COMPILER "${LLVM_BIN_DIR}/clang++" CACHE FILEPATH "C++ compiler")

# ─── Standard library module ───────────────────────────────────────────────────


# ─── Binutils ─────────────────────────────────────────────────────────────────
set(CMAKE_AR "${LLVM_BIN_DIR}/llvm-ar" CACHE FILEPATH "Archiver")
set(CMAKE_NM "${LLVM_BIN_DIR}/llvm-nm" CACHE FILEPATH "Symbol lister")
set(CMAKE_RANLIB "${LLVM_BIN_DIR}/llvm-ranlib" CACHE FILEPATH "Archive indexer")

# ld.lld doesn't exist on macOS — use lld via -fuse-ld instead
if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_LINKER "${LLVM_BIN_DIR}/ld.lld" CACHE FILEPATH "Linker")
endif()

# ─── Analysis tools ───────────────────────────────────────────────────────────
if(EXISTS "${LLVM_BIN_DIR}/clang-tidy")
    set(CLANG_TIDY_EXECUTABLE "${LLVM_BIN_DIR}/clang-tidy" CACHE FILEPATH "clang-tidy")
endif()

if(EXISTS "${LLVM_BIN_DIR}/clangd")
    set(CLANGD_EXECUTABLE "${LLVM_BIN_DIR}/clangd" CACHE FILEPATH "clangd")
endif()

if(EXISTS "${LLVM_BIN_DIR}/clang-format")
    set(CLANG_FORMAT_EXECUTABLE "${LLVM_BIN_DIR}/clang-format" CACHE STRING "clang-format" FORCE)
endif()

message(STATUS "  clang-tidy:   ${CMAKE_CXX_CLANG_TIDY}")
message(STATUS "  clang:        ${CMAKE_CXX_COMPILER}")
message(STATUS "  clangd:       ${CLANGD_EXECUTABLE}")
message(STATUS "  clang-format: ${CLANG_FORMAT_EXECUTABLE}")

get_property(_in_try_compile GLOBAL PROPERTY IN_TRY_COMPILE)
if(NOT _in_try_compile)
  include("${CMAKE_CURRENT_LIST_DIR}/editor_setup.cmake")
endif()