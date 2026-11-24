#pragma once

#include <memory>

#include "lexer_tokens.hpp"
#include "../containers/arena_container.hpp"

namespace lexer {
    class Lexer {
    public:
        std::unique_ptr<containers::ArenaVector<tokens::Token>> tokenize() noexcept;
    };
}
