#pragma once

#include <memory>
#include <vector>
#include <cstdint>
#include <windows.h>
#include <winnt.h>

#include "../binary_structs.hpp"
#include "../../containers/arena_container.hpp"

namespace coff_generator {
    // returns a unique ptr to the final binary output to not overflow the stack
    std::unique_ptr<containers::ArenaVector<uint8_t>> generate_coff_file(binary_structs::ObjectFile& obj_file);
}
