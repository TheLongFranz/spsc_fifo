#include <unistd.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

import std;

import virtual_memory;

TEST_CASE("memory_block minimum size is 1 page") {
  auto       sizes = GENERATE(0, 1, 256, 1024);
  const auto result{spsc::memory::mirrored_block::map("magic_ring_hello", sizes)};
  REQUIRE(result.has_value());
  REQUIRE(result->size_bytes() == spsc::memory::page_size);
}

TEST_CASE("C++ Main") {
  const auto result{spsc::memory::mirrored_block::map("magic_ring_hello", 4096)};
  REQUIRE(result.has_value());
  CHECK(result->size_bytes() == spsc::memory::page_size);
  if (!result.has_value()) {
    std::println("{}", result.error());
  }
}