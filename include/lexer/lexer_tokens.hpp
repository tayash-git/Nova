#pragma once

#include <memory>
#include <string>

#include "../containers/arena_container.hpp"

namespace lexer::tokens {
    enum class TokenType {
        KEYWORD,
        IDENTIFIER,
        OPERATOR,
        TYPE,
        UNC
    };

    struct Token {
        TokenType token_type;
        std::string lexeme;
    };
}
