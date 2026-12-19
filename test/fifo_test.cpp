#include <catch2/catch_test_macros.hpp>

import std;

import spsc_fifo;

TEST_CASE("fifo succeeds on a single thread") {
  spsc::fifo<double, 1024> q;
  REQUIRE(!q.try_pop()); // empty at start

  for (int round = 0; round < 3; ++round) { // 3 rounds forces index wrap
    for (std::size_t i = 0; i < q.size(); ++i) {
      CHECK(q.try_push(i));
    }
    CHECK(!q.try_push(99));
    for (std::size_t i = 0; i < q.size(); ++i) {
      CHECK(q.try_pop() == i);
    }
    CHECK(!q.try_pop()); // empty again
  }

  int next_in{0};
  int next_out{0};
  for (int step = 0; step < 1000; ++step) {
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
  constexpr std::uint64_t         n = 5'000'000;
  spsc::fifo<std::uint64_t, 1024> q;

  std::uint64_t full_spins{0};
  std::uint64_t empty_spins{0};
  std::uint64_t mismatches{0};
  std::uint64_t first_bad{n};

  {
    std::jthread producer{[&] {
      for (std::uint64_t i = 0; i < n;) {
        if (q.try_push(i)) {
          ++i;
        } else {
          ++full_spins; // full is normal: retry
        }
      }
    }};
    std::jthread consumer{[&] {
      for (std::uint64_t expected = 0; expected < n;) {
        if (const auto v = q.try_pop()) {
          if (*v != expected) {
            if (mismatches == 0) {
              first_bad = expected;
            }
            ++mismatches;
          }
          ++expected;
        } else {
          ++empty_spins; // empty is normal: retry
        }
      }
    }};
  } // both threads joined here, so their counters are safe to read

  CAPTURE(first_bad); // printed only if a check fails
  CHECK(mismatches == 0);
  CHECK_FALSE(q.try_pop());
  std::println("concurrent: ok ({} items, hit full {} times, empty {} times)", n, full_spins, empty_spins);
}

// NOLINTBEGIN
TEST_CASE("README") {
  spsc::fifo<std::string_view, 2048> q{};
  const auto                         messages = {"I'm", "afraid", "I", "can't", "do", "that"};

  for (const auto& msg: messages) {
    q.try_push(msg) ? std::print("success ") : std::print("failure ");
  }
  std::puts("");

  auto result = q.try_pop();
  while (result.has_value()) {
    std::print("{} ", result.value());
    result = q.try_pop();
  }
  std::puts("");

  // This doesn't go in the README
  CHECK_FALSE(result.has_value());
}
// NOLINTEND