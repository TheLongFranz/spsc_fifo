#include <catch2/catch_test_macros.hpp>

import std;

import spsc_fifo;

TEST_CASE("fifo succeeds on a single thread") {
  static constexpr std::size_t fifo_size{8};
  spsc::fifo<int, fifo_size>   q;
  REQUIRE(!q.try_pop()); // empty at start

  for (int round = 0; round < 3; ++round) { // 3 rounds forces index wrap
    for (std::size_t i = 0; i < fifo_size; ++i) {
      CHECK(q.try_push(i)); // fill exactly to capacity
    }
    CHECK(!q.try_push(99)); // full: rejected, nothing lost
    for (std::size_t i = 0; i < fifo_size; ++i) {
      CHECK(q.try_pop() == i);
    }
    CHECK(!q.try_pop()); // empty again
  }

  // Interleaved, never full or empty for long.
  int next_in{0};
  int next_out{0};
  for (int step = 0; step < 1000; ++step) { // NOLINT
    if (step % 3 != 2) {
      if (q.try_push(next_in)) {
        ++next_in;
      }
    } else if (auto v = q.try_pop()) {
      CHECK(*v == next_out);
      ++next_out;
    }
  }

  while (auto v = q.try_pop()) {
    CHECK(*v == next_out);
    ++next_out;
  }

  CHECK(next_out == next_in);
  std::println("boundaries: ok");
}

TEST_CASE("fifo succeeds across multiple threads") {
  constexpr std::uint64_t                n = 5'000'000;
  static spsc::fifo<std::uint64_t, 1024> q; // NOLINT
  std::uint64_t                          full_spins{0};
  std::uint64_t                          empty_spins{0};

  {
    std::jthread producer{[&] {
      for (std::uint64_t i = 0; i < n;) {
        if (q.try_push(i)) {
          ++i;
        } else {
          ++full_spins;
        }
      }
    }};
    std::jthread consumer{[&] {
      for (std::uint64_t expected = 0; expected < n;) {
        if (auto v = q.try_pop()) {
          CHECK(*v == expected); // catches loss, duplication and reordering
          ++expected;
        } else {
          ++empty_spins;
        }
      }
    }};
  } // both threads were started before either is joined here

  CHECK(!q.try_pop());
  std::println("concurrent: ok ({} items, hit full {} times, empty {} times)", n, full_spins, empty_spins);
}
