#pragma once

#include <type_traits>

// continue later

template <typename T>
    requires std::is_enum_v<T>
struct ErrorContext {
    ErrorContext(
        T error_type,
        const char* message
    ) {

    }
}
