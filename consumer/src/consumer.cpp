import std;

import spsc_fifo;

int main() {
  constexpr std::uint64_t         n = 5'000'000;
  spsc::fifo<std::uint64_t, 1024> q; // no need for static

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
}