module;

#include <cerrno>
#include <sys/mman.h>
#include <unistd.h>

export module virtual_memory;

import std;

namespace spsc::memory {

  export const std::size_t page_size = [] { // NOLINT
    const auto n = ::sysconf(_SC_PAGESIZE);
    return n > 0 ? static_cast<std::size_t>(n) : std::size_t{4096};
  }();

  [[nodiscard]] auto error_message(std::string_view msg) {
    return std::unexpected(std::format("{}: {}", msg, std::system_category().message(errno)));
  }

  [[nodiscard]] auto map_page(void* addr, std::size_t size, int fd) -> std::expected<void, std::string> {
    if (::mmap(addr, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0) == MAP_FAILED) {
      return error_message("map page");
    }
    return {};
  }

  export class file_descriptor {
    int m_fd;

    explicit file_descriptor(int fd) : m_fd(fd) {}

public:
    ~file_descriptor() { ::close(m_fd); }
    file_descriptor(file_descriptor&& other) noexcept : m_fd{std::exchange(other.m_fd, -1)} {}
    auto operator=(file_descriptor&& other) noexcept -> file_descriptor& {
      if (this != &other) {
        if (m_fd >= 0) {
          ::close(m_fd);
        }
        m_fd = std::exchange(other.m_fd, -1);
      }
      return *this;
    }

    file_descriptor(const file_descriptor&)            = delete;
    file_descriptor& operator=(const file_descriptor&) = delete;

    [[nodiscard]] static auto create(const std::string& fd_name, const std::size_t& bytes) -> std::expected<file_descriptor, std::string> {
      file_descriptor fd{::memfd_create(fd_name.c_str(), MFD_CLOEXEC)};
      if (fd < 0) {
        return error_message("memfd_create");
      }

      if (const int err{::ftruncate(fd, static_cast<off_t>(bytes))}; err != 0) {
        return error_message("ftruncate");
      }

      return fd;
    }

    operator int() const { return m_fd; } // NOLINT warning about implicit conversions which we are relying on here.
  };

  export class memory_block {
protected:
    struct unmap {
      std::size_t bytes;
      void        operator()(void* p) const noexcept { ::munmap(p, bytes * 2); }
    };

    explicit memory_block(std::unique_ptr<std::byte, unmap> mem) : m_mem(std::move(mem)) {}

private:
    std::unique_ptr<std::byte, unmap> m_mem;

public:
    [[nodiscard]] auto size_bytes() const -> std::size_t { return m_mem.get_deleter().bytes; }
    [[nodiscard]] auto data(this auto&& self) { return std::forward_like<decltype(self)>(self.m_mem.get()); }
  };

  export class mirrored_block : public memory_block {
    explicit mirrored_block(std::unique_ptr<std::byte, unmap> mem) : memory_block(std::move(mem)) {}

public:
    [[nodiscard]] static auto map(const std::string& fd_name, const std::size_t& bytes) -> std::expected<memory_block, std::string> {
      const std::size_t size = [&] {
        std::size_t tmp{(bytes + page_size - 1) / page_size * page_size};
        return tmp == 0 ? page_size : tmp;
      }();

      auto fd{file_descriptor::create(fd_name, bytes)};
      if (!fd.has_value()) {
        return error_message(fd.error());
      }

      void* reserved{::mmap(nullptr, 2 * size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)};
      if (reserved == MAP_FAILED) {
        return error_message("mmap reserve");
      }

      std::unique_ptr<std::byte, unmap> mem{static_cast<std::byte*>(reserved), unmap{.bytes = size}};

      for (auto& addr: {mem.get(), mem.get() + size}) { // NOLINT
        if (const auto result{map_page(addr, size, fd.value())}; !result.has_value()) {
          return error_message(result.error());
        }
      }

      return mirrored_block(std::move(mem));
    }
  };

  export template<class T, std::size_t Capacity>
  class mirrored_array {
    auto as_elements(std::byte* p) noexcept -> auto { return std::start_lifetime_as_array<T>(p, 2 * Capacity); }

    template<typename Self>
    using element_for = std::remove_reference_t<decltype(std::forward_like<Self>(std::declval<T&>()))>;

    memory_block m_buffer{mirrored_block::map("fifo", Capacity * sizeof(T)).value()};
    T*           m_data{as_elements(m_buffer.data())};

    [[nodiscard]] auto view(this auto&& self) noexcept -> auto {
      return std::span<element_for<decltype(self)>, Capacity * 2>{self.m_data, Capacity * 2};
    }

public:
    [[nodiscard]] auto size() const -> std::size_t { return m_buffer.size_bytes() / sizeof(T); }
    [[nodiscard]] auto size_bytes() const -> std::size_t { return m_buffer.size_bytes(); }
    auto               operator[](this auto&& self, const std::size_t& i) -> auto& { return self.view()[i]; }
    auto               at(this auto&& self, const std::size_t& i) -> auto { return self.view().at(i); }
    auto               begin(this auto&& self) -> auto { return self.view().begin(); }
    auto               end(this auto&& self) -> auto { return self.view().end(); }
  };

} // namespace spsc::memory