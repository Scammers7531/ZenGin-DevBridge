#include "gameplay/EngineHookGuard.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

using devbridge::gameplay::EngineCall;
using devbridge::gameplay::runGuardedHook;

namespace {
int failures = 0;
int checks = 0;
void check(bool condition, const std::string& name) {
    ++checks;
    if (condition) return;
    ++failures;
    std::cerr << "FAIL " << name << '\n';
}

enum class Fault { None, Before, After, Engine, Forgotten };

struct Outcome {
    int engineCalls = 0;
    int faults = 0;
    bool escaped = false;
};

Outcome run(Fault fault) {
    Outcome outcome;
    const auto engine = [&] {
        ++outcome.engineCalls;
        if (fault == Fault::Engine) throw std::runtime_error("engine");
    };
    try {
        runGuardedHook(
            [&](EngineCall& call) {
                if (fault == Fault::Before) throw std::runtime_error("before");
                if (fault == Fault::Forgotten) return;
                call.run(engine);
                if (fault == Fault::After) throw std::runtime_error("after");
            },
            engine, [&] { ++outcome.faults; });
    } catch (const std::exception& error) {
        outcome.escaped = std::string(error.what()) == "engine";
    }
    return outcome;
}
}

int main() {
    const Outcome clean = run(Fault::None);
    check(clean.engineCalls == 1 && clean.faults == 0 && !clean.escaped, "a clean hook forwards one call");
    const Outcome before = run(Fault::Before);
    check(before.engineCalls == 1 && before.faults == 1 && !before.escaped, "an error before the engine still runs the engine once");
    const Outcome after = run(Fault::After);
    check(after.engineCalls == 1 && after.faults == 1 && !after.escaped, "an error after the engine does not repeat the engine");
    const Outcome engine = run(Fault::Engine);
    check(engine.engineCalls == 1 && engine.faults == 0 && engine.escaped, "an engine error is neither hidden nor repeated");
    const Outcome forgotten = run(Fault::Forgotten);
    check(forgotten.engineCalls == 1 && forgotten.faults == 0, "a body that returns early does not lose the engine call");
    std::cout << "EngineHookGuard: " << checks << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
