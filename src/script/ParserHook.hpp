// Observes the calls and returns of the script interpreter (zCParser::DoStack, Windows x86).
//
// Script libraries such as Ikarus depend on the machine code and the stack of this function:
//  - they replace the exception handler address inside its first instructions (bytes +3 to +6),
//    which also destroys the target of a detour written at the start of the function;
//  - they walk its recursive calls on the stack and expect exactly 88 bytes between two calls,
//    each with the original return address.
// The hook therefore patches two places inside the function, away from these bytes. It adds no
// stack frame and keeps the return address. It exists only between install() and remove().

#pragma once

#include <cstdint>

namespace devbridge::script {

struct ParserHookCallbacks {
    void (*enter)(void* parser, int position, std::uintptr_t frame) noexcept = nullptr;
    void (*leave)(std::uintptr_t frame) noexcept = nullptr;
};

// Places inside the function, as offsets from its start.
struct ParserHookLayout {
    std::uintptr_t enterSite = 0x15;
    std::uintptr_t leaveSite = 0xDBB;
};

// False without any change when the machine code differs from the expected one.
bool installParserHook(std::uintptr_t function, const ParserHookCallbacks& callbacks,
    const ParserHookLayout& layout = {}) noexcept;
// Restores the original bytes. Safe inside a callback: the running stub does not need the patch.
bool removeParserHook() noexcept;
bool parserHookInstalled() noexcept;

}  // namespace devbridge::script