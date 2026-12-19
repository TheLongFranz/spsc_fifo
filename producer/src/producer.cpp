import std;

import spsc_fifo;

int main() { // NOLINT
  constexpr std::uint64_t         n = 5'000'000;
  spsc::fifo<std::uint64_t, 1024> q;

  for (std::uint64_t i = 0; i < n;) {
    if (q.try_push(i)) {
      ++i;
    } else {
    }
  }
}