#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

import std;

import spsc_fifo;

TEST_CASE("fifo succeeds across multiple threads", "[benchmark]") {
  constexpr std::uint64_t                n = 5'000'000;
  static spsc::fifo<std::uint64_t, 1024> q; // NOLINT

  std::uint64_t runs{};
  std::uint64_t full_total{};
  std::uint64_t empty_total{};
  bool          in_order{true};

  BENCHMARK("fifo throughput") {
    std::uint64_t full{};
    std::uint64_t empty{};
    bool          ok{true};
    {
      std::jthread producer{[&] {
        for (std::uint64_t i = 0; i < n;) {
          if (q.try_push(i)) {
            ++i;
          } else {
            ++full;
          }
        }
      }};
      std::jthread consumer{[&] {
        for (std::uint64_t expected = 0; expected < n;) {
          if (auto v = q.try_pop()) {
            if (*v != expected) {
              ok = false;
            }
            ++expected;
          } else {
            ++empty;
          }
        }
      }};
    } // both joined here
    ++runs;
    full_total += full;
    empty_total += empty;
    in_order &= ok;
  };

  CHECK(in_order);
  std::println("per run: full {}, empty {}", full_total / runs, empty_total / runs);
}

TEST_CASE("single threaded fifo throughput", "[benchmark]") {
  static constexpr std::size_t       fifo_size{8};
  spsc::fifo<std::size_t, fifo_size> q;
  REQUIRE(!q.try_pop()); // empty at start

  BENCHMARK("single threaded fifo throughput") {

    for (std::size_t round = 0; round < 3; ++round) { // 3 rounds forces index wrap
      for (std::size_t i = 0; i < fifo_size; ++i) {
        [[maybe_unused]] const auto _{q.try_push(i)};
      }

      [[maybe_unused]] const auto _{!q.try_push(99)};
      for (std::size_t i = 0; i < fifo_size; ++i) {
        [[maybe_unused]] const auto _{q.try_pop()};
      }
      [[maybe_unused]] const auto _{q.try_pop()};
    }

    int next_in{0};
    int next_out{0};
    for (int step = 0; step < 1000; ++step) { // NOLINT
      if (step % 3 != 2) {
        if (q.try_push(next_in)) {
          ++next_in;
        }
      } else if (auto v = q.try_pop()) {
        ++next_out;
      }
    }

    while (auto v = q.try_pop()) {
      ++next_out;
    }

    [[maybe_unused]] const auto _{next_out == next_in};
  };
  std::println("boundaries: ok");
}

TEST_CASE("multi-threaded fifo throughput", "[benchmark]") {
  constexpr std::uint64_t                n = 5'000'000;
  static spsc::fifo<std::uint64_t, 1024> q; // NOLINT

  BENCHMARK("multi-threaded fifo throughput") {
    std::jthread producer{[&] {
      for (std::uint64_t i = 0; i < n;) {
        if (q.try_push(i)) {
          ++i;
        }
      }
    }};
    std::jthread consumer{[&] {
      for (std::uint64_t expected = 0; expected < n;) {
        if (auto v = q.try_pop()) {
          ++expected;
        }
      }
    }};
  };
}