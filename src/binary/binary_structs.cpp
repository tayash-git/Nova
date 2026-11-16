#include "../../include/binary/binary_structs.hpp"

using namespace containers;

namespace binary_structs {
    // SectionStructure

    SectionStructure::SectionStructure(SectionStructure&& target_section)
        : name(std::move(target_section.name)), data(std::move(target_section.data)), relocations(std::move(target_section.relocations)),
        characteristics(target_section.characteristics), has_relocation(target_section.has_relocation) {}

    // ObjectFile

    ObjectFile::ObjectFile(ObjectFile&& object_to_move)
        : sections(std::move(object_to_move.sections)),
        symbol_table(std::move(object_to_move.symbol_table)),
        string_table(std::move(object_to_move.string_table)) {}


    // the pointer to the symbol_table lies right after the relocations so calculate the distance to it
    const uintptr_t ObjectFile::pointer_to_symbols() const {
        uintptr_t total = 0;

        total += sizeof(IMAGE_FILE_HEADER);
        total += get_sizes_of_section_headers();
        total += get_sizes_of_sections();
        total += get_sizes_of_relocations();

        return total;
    }

    const uintptr_t ObjectFile::pointer_to_machinecode_start() const {
        return sizeof(IMAGE_FILE_HEADER) + get_sizes_of_section_headers();
    }

    const uintptr_t ObjectFile::pointer_to_relocations_start() {
        return sizeof(IMAGE_FILE_HEADER) + get_sizes_of_section_headers() + get_sizes_of_sections();
    }

    const size_t ObjectFile::get_sizes_of_section_headers() const {
        return sections.count * sizeof(IMAGE_SECTION_HEADER);
    }

    const size_t ObjectFile::get_sizes_of_sections() const {
        size_t total = 0;

        for (const SectionStructure& section : sections) {
            total += section.data.count;
        }

        return total;
    }

    const size_t ObjectFile::get_sizes_of_relocations() const {
        size_t total = 0;

        for (const SectionStructure& section : sections) {
            total += section.relocations.count * sizeof(IMAGE_RELOCATION);
        }

        return total;
    }
}
