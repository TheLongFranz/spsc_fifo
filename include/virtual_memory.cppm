module;

#include <sys/mman.h>

export module virtual_memory;

import std;

namespace spsc::memory {

  export class mapped_file {};
} // namespace spsc::memory