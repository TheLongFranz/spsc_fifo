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

  export class file_descriptor {
    int  m_fd;
    bool m_has_value;

public:
    explicit file_descriptor(const std::string& fd_name) : m_fd(::memfd_create(fd_name.c_str(), MFD_CLOEXEC)), m_has_value(m_fd >= 0) {}
    ~file_descriptor() {
      ::close(m_fd);
      m_has_value = false;
    }
    file_descriptor(const file_descriptor&)            = delete;
    file_descriptor& operator=(const file_descriptor&) = delete;

    [[nodiscard]] auto has_value() const -> bool { return m_has_value; }

    operator int() const { return m_fd; } // NOLINT warning about implicit conversions which we are relying on here.
  };

  struct unmap {
    std::size_t bytes;
    void        operator()(void* p) const noexcept { ::munmap(p, bytes * 2); }
  };

  export using mapping = std::unique_ptr<std::byte, unmap>;

  export class memory_block {
    mapping     m_mem;
    std::string m_fd_name;
    std::size_t m_size;

    memory_block(std::string fd_name, mapping mem) :
        m_mem(std::move(mem)), m_fd_name(std::move(fd_name)), m_size(mem.get_deleter().bytes) {}

public:
    [[nodiscard]] static auto init(const std::string& fd_name, const std::size_t& min_size) -> std::expected<memory_block, std::string> {
      const std::size_t size = [&] {
        std::size_t tmp{(min_size + page_size - 1) / page_size * page_size};
        return tmp == 0 ? page_size : tmp;
      }();

      file_descriptor fd(fd_name);
      if (!fd.has_value()) {
        return std::unexpected(std::format("memfd_create: {}", std::system_category().message(errno)));
      }

      if (const int err{::ftruncate(fd, static_cast<off_t>(size))}; err != 0) {
        return std::unexpected(std::format("ftruncate: {}", std::system_category().message(errno)));
      }

      void* reserved{::mmap(nullptr, 2 * size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)};

      if (reserved == MAP_FAILED) {
        return std::unexpected(std::format("mmap reserve: {}", std::system_category().message(errno)));
      }

      mapping mem{static_cast<std::byte*>(reserved), unmap{.bytes = size}};

      if (::mmap(mem.get(), size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0) == MAP_FAILED) {
        return std::unexpected("Unable to map first page, ::mmap returned MAP_FAILED");
      }

      if (::mmap(mem.get() + size, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0) == MAP_FAILED) { // NOLINT
        return std::unexpected("Unable to map second page, ::mmap returned MAP_FAILED");
      }

      return memory_block(fd_name, std::move(mem));
    }

    [[nodiscard]] auto size_bytes() const -> std::size_t { return m_size; }
    [[nodiscard]] auto data(this auto&& self) { return std::forward_like<decltype(self)>(self.m_mem.get()); }
  };

  export template<class T, std::size_t Capacity>
  class mirrored_array {
    auto as_elements(std::byte* p) noexcept -> auto { return std::start_lifetime_as_array<T>(p, 2 * Capacity); }

    template<typename Self>
    using element_for = std::remove_reference_t<decltype(std::forward_like<Self>(std::declval<T&>()))>;

    memory_block m_buffer{memory_block::init("fifo", Capacity * sizeof(T)).value()};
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