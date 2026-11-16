#pragma once

#include "../containers/arena_container.hpp"
#include <minwindef.h>
#include <winnt.h>
#include <vector>

namespace binary_structs {
    enum class SectionNames {
        Text,
        Data,
        Rdata,
        Bss
    };

    struct SectionStructure {
        std::string name;
        containers::ArenaVector<uint8_t> data;
        containers::ArenaVector<IMAGE_RELOCATION> relocations;
        DWORD characteristics;
        bool has_relocation;

        SectionStructure() = default;
        SectionStructure(SectionStructure&& target_section);
    };

    struct ObjectFile {
        containers::ArenaVector<SectionStructure> sections;
        containers::ArenaVector<IMAGE_SYMBOL> symbol_table;
        std::vector<unsigned char> string_table;

        ObjectFile() = default;
        ObjectFile(ObjectFile&& object_to_move);

        const uintptr_t pointer_to_symbols() const;
        const uintptr_t pointer_to_machinecode_start() const;
        const uintptr_t pointer_to_relocations_start();

        // ----------------------------------------------------------------------------------------------------------

        const size_t get_sizes_of_section_headers() const;
        const size_t get_sizes_of_sections() const;
        const size_t get_sizes_of_relocations() const;
    };
}
