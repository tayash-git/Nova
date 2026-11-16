#include <cstdint>
#include <cstring>
#include <fstream>
#include <memory>
#include <string_view>
#include <vector>
#include <windows.h>
#include <winnt.h>

#include "../include/binary/coff/coff_generator.hpp"
#include "../include/binary/binary_structs.hpp"
#include "../include/containers/arena_container.hpp"

using namespace binary_structs;
using namespace coff_generator;
using namespace containers;

// hand assembled "Hello World!" for windows x64
//
// equivalent assembly (intel syntax):
//
//   main:
//     sub  rsp, 0x38                           ; 32 bytes shadow space + 5th arg slot + local, keeps rsp 16 byte aligned
//     mov  ecx, -11                            ; STD_OUTPUT_HANDLE
//     call qword ptr [rip + __imp_GetStdHandle]
//     mov  rcx, rax                            ; arg 1: console handle
//     lea  rdx, [rip + message]                ; arg 2: pointer to the string in .rdata
//     mov  r8d, 13                             ; arg 3: length of "Hello World!\n"
//     lea  r9, [rsp + 0x30]                    ; arg 4: pointer to a local DWORD (chars written)
//     mov  qword ptr [rsp + 0x20], 0           ; arg 5: lpReserved = NULL (5th arg goes on the stack)
//     call qword ptr [rip + __imp_WriteConsoleA]
//     xor  ecx, ecx                            ; exit code 0
//     call qword ptr [rip + __imp_ExitProcess]
//     int3                                     ; never reached
//
// every "rip + something" has a 4 byte displacement left as zero. the linker fills those in
// using the relocations below (IMAGE_REL_AMD64_REL32 = target - address right after the 4 bytes)

uint8_t code[] = {
    /* 0x00 */ 0x48, 0x83, 0xEC, 0x38,                                  // sub  rsp, 0x38
    /* 0x04 */ 0xB9, 0xF5, 0xFF, 0xFF, 0xFF,                            // mov  ecx, -11
    /* 0x09 */ 0xFF, 0x15, 0x00, 0x00, 0x00, 0x00,                      // call [rip + __imp_GetStdHandle]    (disp32 at 0x0B)
    /* 0x0F */ 0x48, 0x89, 0xC1,                                        // mov  rcx, rax
    /* 0x12 */ 0x48, 0x8D, 0x15, 0x00, 0x00, 0x00, 0x00,                // lea  rdx, [rip + message]          (disp32 at 0x15)
    /* 0x19 */ 0x41, 0xB8, 0x0D, 0x00, 0x00, 0x00,                      // mov  r8d, 13
    /* 0x1F */ 0x4C, 0x8D, 0x4C, 0x24, 0x30,                            // lea  r9, [rsp + 0x30]
    /* 0x24 */ 0x48, 0xC7, 0x44, 0x24, 0x20, 0x00, 0x00, 0x00, 0x00,    // mov  qword ptr [rsp + 0x20], 0
    /* 0x2D */ 0xFF, 0x15, 0x00, 0x00, 0x00, 0x00,                      // call [rip + __imp_WriteConsoleA]   (disp32 at 0x2F)
    /* 0x33 */ 0x31, 0xC9,                                              // xor  ecx, ecx
    /* 0x35 */ 0xFF, 0x15, 0x00, 0x00, 0x00, 0x00,                      // call [rip + __imp_ExitProcess]     (disp32 at 0x37)
    /* 0x3B */ 0xCC                                                     // int3
};

// "Hello World!\n" without a null terminator, WriteConsoleA takes a length
uint8_t rdata_dat[] = { 'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!', '\n' };

// symbol table indices, the relocations refer to symbols by these
enum SymbolIndex : DWORD {
    SYMBOL_MAIN = 0,
    SYMBOL_MESSAGE,
    SYMBOL_GET_STD_HANDLE,
    SYMBOL_WRITE_CONSOLE_A,
    SYMBOL_EXIT_PROCESS
};

// section numbers in COFF are 1 based (0 means undefined / external)
constexpr SHORT TEXT_SECTION_NUMBER =   1;
constexpr SHORT RDATA_SECTION_NUMBER =  2;

// the string table starts with a 4 byte size (which counts itself), then null terminated names
DWORD add_to_string_table(std::vector<unsigned char>& string_table, std::string_view name) {
    if (string_table.empty())
        string_table.resize(sizeof(DWORD), 0);

    DWORD offset = static_cast<DWORD>(string_table.size());

    string_table.insert(string_table.end(), name.begin(), name.end());
    string_table.push_back('\0');

    // patch the size field at the front
    DWORD total_size = static_cast<DWORD>(string_table.size());
    memcpy(string_table.data(), &total_size, sizeof(total_size));

    return offset;
}

// names with 8 chars or fewer go directly in the symbol, longer ones go in the string table
IMAGE_SYMBOL make_symbol(std::vector<unsigned char>& string_table, std::string_view name,
                         DWORD value, SHORT section_number, WORD type, BYTE storage_class) {
    IMAGE_SYMBOL symbol{};

    if (name.size() <= sizeof(symbol.N.ShortName)) {
        memcpy(symbol.N.ShortName, name.data(), name.size());
    } else {
        symbol.N.Name.Short = 0;
        symbol.N.Name.Long = add_to_string_table(string_table, name);
    }

    symbol.Value =              value;
    symbol.SectionNumber =      section_number;
    symbol.Type =               type;
    symbol.StorageClass =       storage_class;
    symbol.NumberOfAuxSymbols = 0;

    return symbol;
}

IMAGE_RELOCATION make_rel32(DWORD offset_in_section, DWORD symbol_index) {
    IMAGE_RELOCATION relocation{};

    relocation.VirtualAddress =     offset_in_section;
    relocation.SymbolTableIndex =   symbol_index;
    relocation.Type =               IMAGE_REL_AMD64_REL32;

    return relocation;
}

int main()
{
    ObjectFile object_file;

    // ------------------------------------------------------------------------------------------------------
    // .text

    SectionStructure text_section{};
    text_section.name = ".text";
    text_section.characteristics =  IMAGE_SCN_CNT_CODE |
                                    IMAGE_SCN_MEM_EXECUTE |
                                    IMAGE_SCN_MEM_READ |
                                    IMAGE_SCN_ALIGN_16BYTES;
    text_section.has_relocation = true;
    text_section.data.insert_at_end(code, sizeof(code));

    // each one points at the 4 byte displacement the linker has to patch
    text_section.relocations.push_back(make_rel32(0x0B, SYMBOL_GET_STD_HANDLE));
    text_section.relocations.push_back(make_rel32(0x15, SYMBOL_MESSAGE));
    text_section.relocations.push_back(make_rel32(0x2F, SYMBOL_WRITE_CONSOLE_A));
    text_section.relocations.push_back(make_rel32(0x37, SYMBOL_EXIT_PROCESS));

    // ------------------------------------------------------------------------------------------------------
    // .rdata

    SectionStructure rdata_section{};
    rdata_section.name = ".rdata";
    rdata_section.characteristics = IMAGE_SCN_CNT_INITIALIZED_DATA |
                                    IMAGE_SCN_MEM_READ |
                                    IMAGE_SCN_ALIGN_1BYTES;
    rdata_section.has_relocation = false;
    rdata_section.data.insert_at_end(rdata_dat, sizeof(rdata_dat));

    object_file.sections.push_back(std::move(text_section));
    object_file.sections.push_back(std::move(rdata_section));

    // ------------------------------------------------------------------------------------------------------
    // symbols (order has to match SymbolIndex)

    auto& strings = object_file.string_table;

    // main is defined at offset 0 of .text and visible to the linker (the entry point)
    object_file.symbol_table.push_back(make_symbol(strings, "main", 0, TEXT_SECTION_NUMBER,
                                                   IMAGE_SYM_DTYPE_FUNCTION << 4, IMAGE_SYM_CLASS_EXTERNAL));

    // the string lives at offset 0 of .rdata, only used inside this object
    object_file.symbol_table.push_back(make_symbol(strings, "message", 0, RDATA_SECTION_NUMBER,
                                                   IMAGE_SYM_TYPE_NULL, IMAGE_SYM_CLASS_STATIC));

    // imports from kernel32.lib. the __imp_ prefix is the IAT slot holding the function's address,
    // which is why the calls are "call qword ptr [rip + ...]" (an indirect call through that slot)
    object_file.symbol_table.push_back(make_symbol(strings, "__imp_GetStdHandle", 0, IMAGE_SYM_UNDEFINED,
                                                   IMAGE_SYM_TYPE_NULL, IMAGE_SYM_CLASS_EXTERNAL));
    object_file.symbol_table.push_back(make_symbol(strings, "__imp_WriteConsoleA", 0, IMAGE_SYM_UNDEFINED,
                                                   IMAGE_SYM_TYPE_NULL, IMAGE_SYM_CLASS_EXTERNAL));
    object_file.symbol_table.push_back(make_symbol(strings, "__imp_ExitProcess", 0, IMAGE_SYM_UNDEFINED,
                                                   IMAGE_SYM_TYPE_NULL, IMAGE_SYM_CLASS_EXTERNAL));

    // ------------------------------------------------------------------------------------------------------
    // generate and write the object file
    //
    // link with:
    //   link hello.obj kernel32.lib /subsystem:console /entry:main
    //   lld-link hello.obj kernel32.lib /subsystem:console /entry:main

    auto coff_bytes = generate_coff_file(object_file);

    std::ofstream output("hello.obj", std::ios::binary);
    output.write(reinterpret_cast<const char*>(coff_bytes->data()), coff_bytes->size());

    return 0;
}
