#include "script/ParserHook.hpp"

#include <windows.h>

#include <cstring>

namespace devbridge::script {
namespace {

constexpr std::size_t kEnterSize = 7;
constexpr std::size_t kLeaveSize = 5;
// mov eax, fs:[0]; push eax; mov fs:[0], esp; sub esp, 34h; mov eax, [esp+44h]
constexpr unsigned char kEnterCode[] = {0x64, 0xA1, 0x00, 0x00, 0x00, 0x00, 0x50,
    0x64, 0x89, 0x25, 0x00, 0x00, 0x00, 0x00, 0x83, 0xEC, 0x34, 0x8B, 0x44, 0x24, 0x44};
constexpr std::size_t kEnterPrefix = sizeof(kEnterCode) - kEnterSize;
// mov ecx, [esp+44h]; pop edi; pop esi; pop ebp; pop ebx; mov fs:[0], ecx; add esp, 40h; ret 4
constexpr unsigned char kLeaveCode[] = {0x8B, 0x4C, 0x24, 0x44, 0x5F, 0x5E, 0x5D, 0x5B,
    0x64, 0x89, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x83, 0xC4, 0x40, 0xC2, 0x04, 0x00};

ParserHookCallbacks activeCallbacks;
unsigned char* enterSite = nullptr;
unsigned char* leaveSite = nullptr;
std::uintptr_t enterResume = 0;
std::uintptr_t leaveResume = 0;
bool installed = false;

void __cdecl reportEnter(void* parser, std::uintptr_t frame, int position) noexcept {
    if (installed && activeCallbacks.enter) activeCallbacks.enter(parser, position, frame);
}

void __cdecl reportLeave(std::uintptr_t frame) noexcept {
    if (installed && activeCallbacks.leave) activeCallbacks.leave(frame);
}

// Stack here: saved handler, handler, -1, return address, position. ECX holds the parser.
// The frame is identified by the address of its return address.
__declspec(naked) void enterStub() {
    __asm {
        pushfd
        pushad
        mov eax, [esp + 24h + 10h]
        lea edx, [esp + 24h + 0Ch]
        push eax
        push edx
        push ecx
        call reportEnter
        add esp, 0Ch
        popad
        popfd
        sub esp, 34h
        mov eax, [esp + 44h]
        jmp dword ptr [enterResume]
    }
}

// Four saved registers and 34h bytes of locals lie below the saved handler.
__declspec(naked) void leaveStub() {
    __asm {
        pushfd
        pushad
        lea edx, [esp + 24h + 50h]
        push edx
        call reportLeave
        add esp, 4
        popad
        popfd
        mov ecx, [esp + 44h]
        pop edi
        jmp dword ptr [leaveResume]
    }
}

bool writeCode(unsigned char* target, const unsigned char* bytes, std::size_t size) noexcept {
    DWORD protection = 0;
    if (!VirtualProtect(target, size, PAGE_EXECUTE_READWRITE, &protection)) return false;
    std::memcpy(target, bytes, size);
    VirtualProtect(target, size, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), target, size);
    return true;
}

bool writeJump(unsigned char* target, std::size_t size, void (*stub)()) noexcept {
    unsigned char bytes[kEnterSize];
    std::memset(bytes, 0x90, sizeof(bytes));
    const auto distance = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(stub) - reinterpret_cast<std::uintptr_t>(target) - 5);
    bytes[0] = 0xE9;
    std::memcpy(bytes + 1, &distance, sizeof(distance));
    return writeCode(target, bytes, size);
}

bool readable(const unsigned char* address, std::size_t size) noexcept {
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(address, &info, sizeof(info)) || info.State != MEM_COMMIT ||
        (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return address + size <= static_cast<const unsigned char*>(info.BaseAddress) + info.RegionSize;
}

bool matches(const unsigned char* address, const unsigned char* expected, std::size_t size) noexcept {
    return readable(address, size) && std::memcmp(address, expected, size) == 0;
}

}  // namespace

bool installParserHook(std::uintptr_t function, const ParserHookCallbacks& callbacks,
    const ParserHookLayout& layout) noexcept {
    if (installed) return false;
    auto* enter = reinterpret_cast<unsigned char*>(function + layout.enterSite);
    auto* leave = reinterpret_cast<unsigned char*>(function + layout.leaveSite);
    if (!matches(enter - kEnterPrefix, kEnterCode, sizeof(kEnterCode)) ||
        !matches(leave, kLeaveCode, sizeof(kLeaveCode))) return false;
    enterSite = enter;
    leaveSite = leave;
    enterResume = reinterpret_cast<std::uintptr_t>(enter) + kEnterSize;
    leaveResume = reinterpret_cast<std::uintptr_t>(leave) + kLeaveSize;
    activeCallbacks = callbacks;
    if (!writeJump(leave, kLeaveSize, &leaveStub)) return false;
    if (!writeJump(enter, kEnterSize, &enterStub)) {
        writeCode(leave, kLeaveCode, kLeaveSize);
        return false;
    }
    installed = true;
    return true;
}

bool removeParserHook() noexcept {
    if (!installed) return true;
    const bool enterRestored = writeCode(enterSite, kEnterCode + kEnterPrefix, kEnterSize);
    const bool leaveRestored = writeCode(leaveSite, kLeaveCode, kLeaveSize);
    if (!enterRestored || !leaveRestored) return false;
    installed = false;
    return true;
}

bool parserHookInstalled() noexcept { return installed; }

}  // namespace devbridge::script