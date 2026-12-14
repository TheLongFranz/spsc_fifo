#include <cstdio>
import std;

import spsc_fifo;

#define CHECK(cond)                                                                                                                        \
  do {                                                                                                                                     \
    if (!(cond)) {                                                                                                                         \
      std::println(stderr, "FAIL {}:{}  {}", __FILE__, __LINE__, #cond);                                                                   \
      std::abort();                                                                                                                        \
    }                                                                                                                                      \
  } while (0)

namespace {
  // NOLINTBEGIN
  // Single-threaded: empty / full boundaries and FIFO order across the wrap
  // point.
  void test_boundaries() {
    spsc::fifo<int, 8> q;
    CHECK(!q.try_pop()); // empty at start

    for (int round = 0; round < 3; ++round) { // 3 rounds forces index wrap
      for (int i = 0; i < 8; ++i)
        CHECK(q.try_push(i)); // fill exactly to capacity
      CHECK(!q.try_push(99)); // full: rejected, nothing lost
      for (int i = 0; i < 8; ++i)
        CHECK(q.try_pop() == i);
      CHECK(!q.try_pop()); // empty again
    }

    // Interleaved, never full or empty for long.
    int next_in = 0, next_out = 0;
    for (int step = 0; step < 1000; ++step) {
      if (step % 3 != 2) {
        if (q.try_push(next_in))
          ++next_in;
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

  // Two threads running at the same time. Pushes far more than capacity, so the
  // full and empty paths are hit constantly, and checks every value arrives in
  // order.
  void test_concurrent() {
    constexpr std::uint64_t                N = 5'000'000;
    static spsc::fifo<std::uint64_t, 1024> q; // static: keep big buffers off the stack
    std::uint64_t                          full_spins = 0, empty_spins = 0;

    {
      std::jthread producer{[&] {
        for (std::uint64_t i = 0; i < N;) {
          if (q.try_push(i))
            ++i;
          else
            ++full_spins;
        }
      }};
      std::jthread consumer{[&] {
        for (std::uint64_t expected = 0; expected < N;) {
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
    std::println("concurrent: ok ({} items, hit full {} times, empty {} times)", N, full_spins, empty_spins);
  }
  // NOLINTEND
} // namespace

int main() { // NOLINT
  test_boundaries();
  test_concurrent();
}