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

    template <typename T, size_t reserve_count = ALLOCATOR_RESERVE_SIZE>
    class ArenaAllocator final : public IAllocator<T> {
    public:
        using type_name = T;

        ArenaAllocator()
            : committed(ALLOCATOR_COMMIT_SIZE), offset(0), count(0) {
            memory = reinterpret_cast<uintptr_t>(VirtualAlloc(
                nullptr,
                committed,
                MEM_RESERVE,
                PAGE_NOACCESS
            ));

            if (!memory)
                throw std::bad_alloc();
        }

        ArenaAllocator(const ArenaAllocator<T>& other);

        ArenaAllocator(const ArenaAllocator<T>&& other);

        template <typename U>
        ArenaAllocator(const ArenaAllocator<U>& other)
            : memory(other.memory) {}

        ~ArenaAllocator() {
            if (ref_count.use_count() > 1)
                return;

            // free memory once no more references to the pool exist
            VirtualFree(
                reinterpret_cast<LPVOID>(memory),
                0,
                MEM_RELEASE
            );
        }

        [[nodiscard]] [[using gnu: hot, malloc]]
        T* allocate(const size_t alloc_amount) {
            while (!enough_committed(alloc_amount))
                if (auto result = resize_memory(); !result) [[unlikely]]
                    return nullptr; // implement custom error handler

            
        }

        void deallocate(T* ptr, size_t) {}

        template <typename U>
        bool operator==(const ArenaAllocator<U>& other) noexcept {
            return this->memory == other.memory;
        }

    private:
        std::shared_ptr<int8_t> ref_count;      // how many allocators share the memory pool
        uintptr_t   memory;         // the start of the pool
        ptrdiff_t   offset;         // the offset from the start to the next free slot
        size_t      count;          // how many elements
        size_t      committed;      // how many bytes have been committed

        std::expected<void, MemoryError> resize_memory() {
            if (!enough_for_reserve()) [[unlikely]]
                return std::unexpected(MemoryError::OutOfMemory);

            auto ok = VirtualAlloc(
                reinterpret_cast<LPVOID>(memory + committed),
                committed,
                MEM_COMMIT,
                PAGE_READWRITE
            );

            committed *= 2;

            return {};
        }

        bool enough_committed(const size_t alloc_amount) {
            uintptr_t free_slot = memory + offset;
            uintptr_t memory_end = memory + committed;

            if (free_slot + alloc_amount < memory_end)
                return true;
            else
                return false;
        }

        bool enough_for_reserve(const size_t commit_amount) {
            uintptr_t memory_end = memory + reserve_count;
            uintptr_t commit_end = memory + committed;

            if (commit_end + commit_end < memory_end)
                return true;
            else
                return false;
        }
    };
}
