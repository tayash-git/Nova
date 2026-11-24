#include "../../include/lexer/lexer.hpp"
#include <memory>

namespace lexer {
    std::unique_ptr<containers::ArenaVector<tokens::Token>> Lexer::tokenize(
        
    ) noexcept {
        auto token_container = std::make_unique<containers::ArenaVector<tokens::Token>>();

        
    }
}
