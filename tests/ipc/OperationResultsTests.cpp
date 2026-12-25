// T03, T04 and T06 without the game: operation IDs, refusals and partial item removal.
#include "gameplay/StackRemoval.hpp"
#include "ipc/OperationResults.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace devbridge::ipc;
using devbridge::gameplay::removeStacks;
using nlohmann::json;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const std::string& name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name.c_str()); }
}
using Match = OperationLedger::Match;

struct Bag {
    std::vector<int> stacks;
    int refuseFrom = 99, calls = 0;   // the engine ignores the n-th and later removals
    bool countable = true;
    std::size_t selected = 0;
    int count() const { if (!countable) return -1; int sum = 0; for (int n : stacks) sum += n; return sum; }
    int next() { for (selected = 0; selected < stacks.size(); ++selected) if (stacks[selected] > 0) return stacks[selected]; return 0; }
    void remove(int n) { if (++calls < refuseFrom) stacks[selected] -= n; }
    auto take(int amount) {
        return removeStacks(amount, [this] { return count(); }, [this] { return next(); }, [this](int n) { remove(n); });
    }
};
}  // namespace

int main() {
    const auto create = [](int slot, json name = nullptr, bool overwrite = false) {
        return json{{"type", "save_create"}, {"slot", slot}, {"name", name}, {"overwrite", overwrite}};
    };
    const json load = {{"type", "save_load"}, {"slot", 1}};
    {
        OperationLedger ledger(3);
        check(ledger.match("a", create(1)) == Match::New && !ledger.result("a"), "an unknown ID is new");
        ledger.begin("a", create(1));
        ledger.store("a", {{"status", "completed"}, {"slot", 1}});
        check(ledger.match("a", create(1)) == Match::Same && (*ledger.result("a"))["slot"] == 1, "the same intent returns the result");
        check(ledger.match("a", create(2)) == Match::Conflict, "another slot is a conflict");
        check(ledger.match("a", load) == Match::Conflict, "another kind of operation is a conflict");
        check(ledger.match("a", create(1, "x")) == Match::Conflict, "another name is a conflict");
        check(ledger.match("a", create(1, nullptr, true)) == Match::Conflict, "another overwrite decision is a conflict");
        ledger.store("missing", {{"status", "completed"}});
        check(!ledger.result("missing"), "a result needs a recorded intent");
        for (const char* id : {"b", "c", "d"}) ledger.begin(id, load);
        check(ledger.size() == 3 && ledger.match("a", create(1)) == Match::New && ledger.match("d", load) == Match::Same, "old entries expire");
    }
    {
        const auto complete = [](json value) { completeFailure(value); return value; };
        json refused = complete({{"ok", false}, {"status", "rejected"}, {"engine_accepted", false}});
        check(refused["error_code"] == "operation_rejected" && refused["error"].is_string() && refused["status"] == "rejected" &&
              refused["engine_accepted"] == false, "a refusal gets an error and keeps its fields");
        check(complete({{"ok", false}, {"status", "cancelled"}})["error_code"] == "operation_cancelled", "a cancelled fight is not a cancelled request");
        check(complete({{"ok", false}, {"reason", "x"}})["error"] == "the operation did not succeed: x", "the reason is repeated in the text");
        check(complete({{"ok", false}})["error_code"] == "operation_unconfirmed", "no status");
        const json own = {{"ok", false}, {"error_code", "timeout"}, {"error", "late"}};
        check(complete(own) == own, "an existing error is not changed");
        const json success = {{"ok", true}, {"status", "submitted"}};
        check(complete(success) == success, "a success is not changed");
        check(complete({{"status", "x"}}) == json({{"status", "x"}}), "a missing ok is not guessed");
    }
    {
        Bag bag{{3, 2, 5}};
        auto result = bag.take(4);
        check(result.complete() && result.removed() == 4 && bag.count() == 6, "removal over two entries");
        Bag second{{3, 2, 5}, 2};
        result = second.take(4);
        check(!result.complete() && !result.untouched() && result.before == 10 && result.after == 7 && result.removed() == 3 &&
              result.reason == "unexpected_amount", "the second refusal reports the partial change");
        Bag first{{3, 2}, 1};
        result = first.take(1);
        check(!result.complete() && result.untouched() && first.count() == 5, "an immediate refusal changes nothing");
        Bag few{{2}};
        result = few.take(3);
        check(result.reason == "no_removable_entry" && result.removed() == 2, "too few items");
        Bag blind{{2}};
        blind.countable = false;
        result = blind.take(1);
        check(result.reason == "inventory_not_countable" && blind.calls == 0 && result.removed() == -1, "nothing is removed without a count");
    }
    std::printf("OperationResults: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
