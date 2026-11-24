#include <concepts>
#include <iostream>
#include <type_traits>

#include "arena_container.hpp"

namespace containers {
    class ArenaStream {
    public:
        [[gnu::hot]] ArenaStream&    operator<<(uint8_t data);       // insert operator
        [[gnu::hot]] uint8_t         operator>>(uint8_t& data);      // read operator

    private:
        ArenaVector<uint8_t> memory;
        size_t position;
    };
}
