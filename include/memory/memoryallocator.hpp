#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory.h>
#include <memory>
#include <memoryapi.h>
#include <expected>
#include <new>
#include <type_traits>
#include <winnt.h>

#include "../config/config.hpp"
#include "memoryallocator_errors.hpp"
#include "memoryallocator_object_tracker.hpp"

// Switching to using a shared pointer instead of a raw uintptr_t for the base memory (this is for copy constructors)

using namespace config;

namespace memoryallocator {
    template <typename T>
    class IAllocator {
        protected:
            virtual LPVOID  alloc(size_t bytes, short alignment) = 0;
            virtual void    dealloc(LPVOID pointer) = 0;
        public:
            virtual ~IAllocator() = default;
    };

    template <typename T>
    class ArenaAllocator final : public IAllocator<T> {
        public:
            using type_name = T;

            ArenaAllocator();
            ArenaAllocator(const ArenaAllocator<T>& other);
            ArenaAllocator(const ArenaAllocator<T>&& other);

            template <typename U>
            ArenaAllocator(const ArenaAllocator<U>& other)
                : memory(other.memory) {}

            ~ArenaAllocator();

            [[nodiscard]] [[using gnu: hot, malloc]]
            T* allocate(size_t amount);

            void deallocate(T* ptr, size_t);

            template <typename U>
            bool operator==(const ArenaAllocator<U>& other) noexcept {
                return this->memory == other.memory;
            }

        private:
            void*       memory;         // the start of the pool
            void*       position;       // the current position in the allocator
            size_t      count;          // how many elements
            size_t      commited;       // how many bytes have been committed

            std::expected<void, MemoryError> resize_memory();       // commits 2x the current committed memory

            bool        enough_for_commit();
            bool        enough_for_reserve();
    };
}
