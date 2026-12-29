// Windows x86 test of the script interpreter hook against a function with the engine's stack layout.
//
// It repeats what the Ikarus script library does to zCParser::DoStack: it replaces the exception
// handler address in the first instructions and walks the recursive calls on the machine stack.
// A detour at the start of the function fails both; v1.1.0 crashed in mods for this reason.

#include "script/ParserFrames.hpp"
#include "script/ParserHook.hpp"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {

int failures = 0;
void check(bool condition, const char* name) {
    std::printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) ++failures;
}

struct FakeParser { int marker = 7; };

int deepest = 0;                    // nested calls per run
int bodyCalls = 0;
bool keepsRegisters = true;
std::vector<std::uintptr_t> frames; // as Ikarus sees them: address of the return address

void __cdecl functionBody(FakeParser* parser, int position, std::uintptr_t frame);
void __cdecl unusedHandler() {}

// Same instructions at the start and at the end as in the engine, 88 bytes between recursive calls.
__declspec(naked) void interpreter() {
    __asm {
        push 0FFFFFFFFh
        push offset unusedHandler
        mov eax, fs:[0]
        push eax
        mov fs:[0], esp
        sub esp, 34h
        mov eax, [esp + 44h]
        push ebx
        push ebp
        push esi
        push edi
        mov ebp, ecx
        lea ecx, [esp + 50h]
        push ecx
        push eax
        push ebp
        call functionBody
        add esp, 0Ch
        mov ecx, [esp + 44h]
        pop edi
        pop esi
        pop ebp
        pop ebx
        mov fs:[0], ecx
        add esp, 40h
        ret 4
    }
}

// The recursive call of the engine: arguments, call, and the return address Ikarus looks for.
__declspec(naked) void __cdecl callInterpreter(FakeParser*, int) {
    __asm {
        push ebx
        push esi
        mov ebx, 11223344h
        mov esi, 55667788h
        mov ecx, [esp + 0Ch]
        push dword ptr [esp + 10h]
        call interpreter
        cmp ebx, 11223344h
        jne damaged
        cmp esi, 55667788h
        jne damaged
        pop esi
        pop ebx
        ret
    damaged:
        mov keepsRegisters, 0
        pop esi
        pop ebx
        ret
    }
}

struct Event { bool enter; int position; };
std::vector<Event> events;
devbridge::script::ParserFrames tracked;
void* seenParser = nullptr;
bool removeInside = false;

void onEnter(void* parser, int position, std::uintptr_t frame) noexcept {
    seenParser = parser;
    tracked.enter(frame, position);
    events.push_back({true, position});
    if (removeInside && events.size() == 2) devbridge::script::removeParserHook();
}
void onLeave(std::uintptr_t frame) noexcept {
    int position = 0;
    if (tracked.leave(frame, position)) events.push_back({false, position});
}

void __cdecl functionBody(FakeParser* parser, int position, std::uintptr_t frame) {
    ++bodyCalls;
    if (parser->marker != 7) ++failures;
    frames.push_back(frame);
    if (position < deepest) callInterpreter(parser, position + 1);
}

std::vector<std::ptrdiff_t> run(FakeParser& parser, int depth) {
    deepest = depth; bodyCalls = 0; frames.clear(); events.clear(); tracked.clear();
    callInterpreter(&parser, 1);
    std::vector<std::ptrdiff_t> distances;
    for (std::size_t i = 1; i < frames.size(); ++i) distances.push_back(static_cast<std::ptrdiff_t>(frames[i - 1] - frames[i]));
    return distances;
}

std::size_t find(const unsigned char* code, const unsigned char* bytes, std::size_t size) {
    for (std::size_t i = 0; i < 256; ++i) if (std::memcmp(code + i, bytes, size) == 0) return i;
    return 0;
}

}  // namespace

int main() {
    using namespace devbridge::script;
    auto* code = reinterpret_cast<unsigned char*>(&interpreter);
    if (code[0] == 0xE9) code += 5 + *reinterpret_cast<std::int32_t*>(code + 1); // incremental link table
    const unsigned char tail[] = {0x8B, 0x4C, 0x24, 0x44, 0x5F, 0x5E, 0x5D, 0x5B};
    ParserHookLayout layout;
    layout.leaveSite = find(code, tail, sizeof(tail));
    check(code[0] == 0x6A && code[2] == 0x68 && layout.leaveSite != 0, "the test function has the layout of the engine");
    const auto address = reinterpret_cast<std::uintptr_t>(code);
    const ParserHookCallbacks callbacks{&onEnter, &onLeave};
    std::vector<unsigned char> original(code, code + layout.leaveSite + 32);
    FakeParser parser;

    const auto plain = run(parser, 6);
    check(bodyCalls == 6 && events.empty(), "without the hook the function runs unobserved");

    ParserHookLayout wrong = layout; wrong.leaveSite += 1;
    check(!installParserHook(address, callbacks, wrong) && std::memcmp(code, original.data(), original.size()) == 0,
        "different machine code is refused without a change");

    check(installParserHook(address, callbacks, layout) && parserHookInstalled(), "the hook installs");
    check(!installParserHook(address, callbacks, layout), "a second installation is refused");
    check(std::memcmp(code, original.data(), 0x15) == 0, "the start of the function stays untouched");

    // Ikarus: replace the exception handler address at +3 while the hook is active.
    DWORD protection = 0;
    VirtualProtect(code, 16, PAGE_EXECUTE_READWRITE, &protection);
    const std::uint32_t handler = 0x306F3EC8u; // the value written in the analysed crash
    std::uint32_t previous = 0;
    std::memcpy(&previous, code + 3, 4);
    std::memcpy(code + 3, &handler, 4);

    const auto traced = run(parser, 6);
    check(bodyCalls == 6, "calls work after the handler address was replaced");
    check(traced == plain, "the hook adds no bytes between two calls on the stack");
    bool nested = events.size() == 12 && seenParser == &parser;
    for (int i = 0; nested && i < 6; ++i)
        nested = events[i].enter && events[i].position == i + 1 && !events[11 - i].enter && events[11 - i].position == i + 1;
    check(nested, "nested calls and returns are observed in order with their positions");
    check(keepsRegisters, "saved registers keep their values");

    for (int i = 0; i < 20000; ++i) run(parser, 3);
    check(bodyCalls == 3 && events.size() == 6 && tracked.depth() == 0, "repeated calls stay balanced");

    check(removeParserHook() && !parserHookInstalled(), "the hook is removed");
    std::memcpy(original.data() + 3, &handler, 4);
    check(std::memcmp(code, original.data(), original.size()) == 0, "removal restores the code and keeps the new handler address");
    run(parser, 4);
    check(bodyCalls == 4 && events.empty(), "after removal nothing is observed");

    // The trace reaches its limit inside a callback, with several calls still running.
    check(installParserHook(address, callbacks, layout), "the hook installs again");
    removeInside = true;
    run(parser, 5);
    check(bodyCalls == 5 && !parserHookInstalled() && events.size() == 2, "removal inside a callback is safe");
    removeInside = false;
    check(std::memcmp(code, original.data(), original.size()) == 0, "removal inside a callback restores the code");

    std::memcpy(code + 3, &previous, 4);
    VirtualProtect(code, 16, protection, &protection);

    // The reason of the crash: a five-byte jump at the start of the function covers +0 to +4.
    unsigned char detour[7] = {0xE9, 0x8B, 0xE3, 0x6D, 0x71, 0xCC, 0xCC};
    std::memcpy(detour + 3, &handler, 4);
    std::uint32_t distance = 0;
    std::memcpy(&distance, detour + 1, 4);
    check(0x00791965u + distance == 0x3F41FCF0u, "a detour at the start would jump to the address of the analysed crash");

    std::printf("%s\n", failures ? "FAILED" : "All parser hook tests passed.");
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}