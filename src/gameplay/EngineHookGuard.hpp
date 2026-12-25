#pragma once

#include <utility>

namespace devbridge::gameplay {

// Counts one engine call that a hook has to forward.
class EngineCall {
public:
    template <class Function>
    void run(Function&& function) {
        inside_ = true;
        std::forward<Function>(function)();
        inside_ = false;
        done_ = true;
    }
    bool inside() const { return inside_; }
    bool done() const { return done_; }

private:
    bool inside_ = false;
    bool done_ = false;
};

// Runs the body of a hook. The body observes the game and forwards the engine call through
// EngineCall::run. An error of the plugin must not end the game and must not swallow or repeat the
// engine call: the engine runs exactly once, also when the body fails before it.
// An exception that comes from the engine itself goes on to the engine unchanged.
template <class Body, class Engine, class OnFault>
void runGuardedHook(Body&& body, Engine&& engine, OnFault&& onFault) {
    EngineCall call;
    try {
        body(call);
    } catch (...) {
        if (call.inside()) throw;
        onFault();
    }
    if (!call.done()) engine();
}

} // namespace devbridge::gameplay
