module;

export module spsc_fifo;

import std;

import virtual_memory;

namespace spsc {

  export constexpr std::size_t cache_line{64};

  export template<class T, std::size_t Capacity>
    requires(std::is_trivially_copyable_v<T> && std::has_single_bit(Capacity))
  class fifo {
    alignas(cache_line) memory::mirrored_array<T, Capacity> m_buffer;
    alignas(cache_line) std::atomic<std::size_t> m_read;
    alignas(cache_line) std::atomic<std::size_t> m_write;
    static constexpr auto mask{Capacity - 1};

public:
    [[nodiscard]] auto try_push(const T& value) noexcept -> bool {
      const auto w{m_write.load(std::memory_order_relaxed)};

      if (w - m_read.load(std::memory_order_acquire) == Capacity) {
        return false;
      }

      m_buffer[w & mask] = value;

      m_write.store(w + 1, std::memory_order_release);
      return true;
    }

    [[nodiscard]] auto try_pop() noexcept -> std::optional<T> {
      const auto r{m_read.load(std::memory_order_relaxed)};

      if (r == m_write.load(std::memory_order_acquire)) {
        return std::nullopt;
      }

      const T value{m_buffer[r & mask]};

      m_read.store(r + 1, std::memory_order_release);

      return value;
    }

    [[nodiscard]] auto size() const -> std::size_t { return m_buffer.size(); }
    [[nodiscard]] auto size_bytes() const -> std::size_t { return m_buffer.size_bytes(); }
    auto               begin(this auto&& self) -> auto { return self.m_buffer.begin(); }
    auto               end(this auto&& self) -> auto { return self.m_buffer.end(); }
  };

} // namespace spsc
