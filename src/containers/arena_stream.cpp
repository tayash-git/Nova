#include "../../include/containers/arena_stream.hpp"

namespace containers {
    ArenaStream& ArenaStream::operator<<(uint8_t data) {
        memory.push_back(data);
        return *this;
    }
}
