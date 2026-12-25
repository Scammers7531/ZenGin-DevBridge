// T01: one engine effect per request under every scripted file fault, without the game.
#include "ipc/Publication.hpp"

#include "json.hpp"

#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

using namespace devbridge::ipc;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const std::string& name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name.c_str()); }
}

constexpr std::size_t kLimit = 65536;
const std::filesystem::path kDirectory = "exchange";

std::string requestText(const std::string& id) { return nlohmann::json{{"id", id}, {"command", "item_drop"}}.dump(); }

// An in-memory directory. fault(operation, count) decides whether the count-th call of an
// operation fails; foreign deletions are counted.
struct FakeFiles final : Files {
    std::map<std::string, std::string> content;
    std::map<std::string, int> calls;
    std::function<bool(const std::string&, int)> fault = [](const std::string&, int) { return false; };
    std::function<void(const std::string&, int)> before = [](const std::string&, int) {};
    int published = 0;
    std::vector<std::string> removed;

    bool failing(const std::string& operation) {
        const int count = ++calls[operation];
        before(operation, count);
        return fault(operation, count);
    }
    ReadStatus read(const std::filesystem::path& path, std::size_t limit, std::string& text) override {
        text.clear();
        if (failing("read")) return ReadStatus::Unavailable;
        const auto found = content.find(path.filename().string());
        if (found == content.end()) return ReadStatus::Missing;
        text = found->second.substr(0, limit + 1);
        return text.size() > limit ? ReadStatus::TooLarge : ReadStatus::Ok;
    }
    bool write(const std::filesystem::path& path, const std::string& text) override {
        if (failing("write")) return false;
        content[path.filename().string()] = text;
        return true;
    }
    bool replace(const std::filesystem::path& from, const std::filesystem::path& to) override {
        if (failing("replace")) return false;
        content[to.filename().string()] = content[from.filename().string()];
        content.erase(from.filename().string());
        ++published;
        return true;
    }
    RemoveStatus removeIfUnchanged(const std::filesystem::path& path, std::size_t limit,
                                   const std::string& expected) override {
        if (failing("remove")) return RemoveStatus::Unavailable;
        const auto found = content.find(path.filename().string());
        if (found == content.end()) return RemoveStatus::Missing;
        if (found->second.substr(0, limit + 1) != expected) return RemoveStatus::Changed;
        removed.push_back(nlohmann::json::parse(expected)["id"].get<std::string>());
        content.erase(found);
        return RemoveStatus::Removed;
    }
};

// The request loop of the plugin. An effect is counted when a request is dispatched.
struct Plugin {
    FakeFiles& files;
    PublicationState state;
    std::map<std::string, int> effects;
    std::string payload;
    std::uint64_t now = 1000;

    void frame() {
        now += 200;
        switch (state.next(now)) {
        case PublicationState::Work::Publish:
            state.published(publishResponse(files, kDirectory, kLimit, state.id(), payload), now);
            return;
        case PublicationState::Work::CleanUp:
            state.cleaned(removeAnsweredRequest(files, kDirectory / "request.json", kLimit, state.id()), now);
            return;
        case PublicationState::Work::None: break;
        }
        if (!state.idle()) return;
        std::string text;
        if (files.read(kDirectory / "request.json", kLimit, text) != ReadStatus::Ok) return;
        const std::string id = nlohmann::json::parse(text)["id"].get<std::string>();
        ++effects[id];
        payload = nlohmann::json{{"id", id}, {"ok", true}}.dump();
        state.responseReady(id);
    }
    void frames(int count) { for (int i = 0; i < count; ++i) frame(); }
};

// The algorithm of v0.9.5: "cannot read" and "different ID" were one answer.
struct FormerPlugin {
    FakeFiles& files;
    std::map<std::string, int> effects;
    std::string pending, removal;

    bool matches(const std::string& id) {
        std::string text;
        return files.read(kDirectory / "request.json", kLimit, text) == ReadStatus::Ok &&
            nlohmann::json::parse(text)["id"].get<std::string>() == id;
    }
    void frame() {
        if (!pending.empty()) {
            const std::string id = pending;
            if (!matches(id)) { pending.clear(); return; }
            if (!files.write(kDirectory / "response.tmp", "{}") ||
                !files.replace(kDirectory / "response.tmp", kDirectory / "response.json")) return;
            if (matches(id) && files.removeIfUnchanged(kDirectory / "request.json", kLimit, requestText(id)) !=
                RemoveStatus::Removed && matches(id)) removal = id;
            pending.clear();
            return;
        }
        std::string text;
        if (files.read(kDirectory / "request.json", kLimit, text) != ReadStatus::Ok) return;
        const std::string id = nlohmann::json::parse(text)["id"].get<std::string>();
        if (id == removal) { files.content.erase("request.json"); removal.clear(); return; }
        ++effects[id];
        pending = id;
    }
};

using Fault = std::function<bool(const std::string&, int)>;
struct Case { const char* name; Fault fault; bool formerRepeats; };

const std::vector<Case> kTransient = {
    {"no fault", [](const std::string&, int) { return false; }, false},
    {"one read fails before the publication", [](const std::string& op, int n) { return op == "read" && n == 2; }, true},
    {"ten reads fail before the publication", [](const std::string& op, int n) { return op == "read" && n >= 2 && n < 12; }, true},
    {"the read after the publication fails", [](const std::string& op, int n) { return op == "read" && n == 3; }, true},
    {"reads and removals fail after the publication",
        [](const std::string& op, int n) { return (op == "read" && n >= 3 && n < 9) || (op == "remove" && n < 4); }, true},
    {"the request stays locked against deletion", [](const std::string& op, int n) { return op == "remove" && n < 6; }, false},
    {"the response cannot be written", [](const std::string& op, int n) { return op == "write" && n < 5; }, false},
    {"the response cannot be renamed", [](const std::string& op, int n) { return op == "replace" && n < 5; }, false},
};
}  // namespace

int main() {
    // Every transient fault, ten times: one effect, one answer, and the next request is served.
    for (const auto& item : kTransient) {
        for (int round = 0; round < 10; ++round) {
            FakeFiles files;
            files.fault = item.fault;
            Plugin plugin{files, {}, {}, {}, 1000};
            files.content["request.json"] = requestText("first");
            plugin.frames(120);
            const std::string name = std::string(item.name) + ": ";
            check(plugin.effects["first"] == 1, name + "the effect happens exactly once");
            check(files.content.count("response.json") == 1 && files.content.count("request.json") == 0,
                  name + "the answer is visible and the request is gone");
            check(plugin.state.idle(), name + "the loop is idle again");
            files.content["request.json"] = requestText("second");
            plugin.frames(5);
            check(plugin.effects["second"] == 1 && plugin.effects["first"] == 1, name + "the next request is served once");
        }
        // Negative control: the scenarios really detect the former behaviour.
        FakeFiles files;
        files.fault = item.fault;
        FormerPlugin former{files, {}, {}, {}};
        files.content["request.json"] = requestText("first");
        for (int i = 0; i < 120; ++i) former.frame();
        check((former.effects["first"] > 1) == item.formerRepeats, std::string(item.name) + ": former algorithm");
    }

    // A lasting fault: no second effect, a bounded number of attempts, and progress afterwards.
    for (const char* stage : {"before", "after"}) {
        FakeFiles files;
        bool broken = true;
        const int from = std::string(stage) == "before" ? 2 : 3;
        files.fault = [&](const std::string& op, int n) { return broken && op == "read" && n >= from; };
        Plugin plugin{files, {}, {}, {}, 1000};
        files.content["request.json"] = requestText("first");
        plugin.frames(1500);  // five minutes
        check(plugin.effects["first"] == 1, "lasting read fault: one effect");
        check(!plugin.state.idle(), "lasting read fault: the outcome stays open");
        check(files.calls["read"] < 170, "lasting read fault: attempts are at least two seconds apart");
        check(files.published == (from == 3 ? 1 : 0), "lasting read fault: nothing is published on a guess");
        broken = false;
        plugin.frames(12);
        check(plugin.state.idle() && files.published == 1 && files.content.count("request.json") == 0,
              "lasting read fault: the same outcome is settled after the fault");
        files.content["request.json"] = requestText("second");
        plugin.frames(5);
        check(plugin.effects["first"] == 1 && plugin.effects["second"] == 1, "lasting read fault: the next request is served");
    }

    // The operator removes the request while the game executes it.
    {
        FakeFiles files;
        Plugin plugin{files, {}, {}, {}, 1000};
        files.content["request.json"] = requestText("first");
        plugin.frame();
        files.content.erase("request.json");
        plugin.frames(3);
        check(plugin.state.idle() && files.published == 0, "a withdrawn request gets no answer");
    }
    // Another client replaced the request at each possible moment. Its file must survive.
    for (const char* operation : {"read", "write", "replace", "remove"}) {
        for (int count = 1; count <= 3; ++count) {
            FakeFiles files;
            files.before = [&](const std::string& op, int n) {
                if (op == operation && n == count) files.content["request.json"] = requestText("foreign");
            };
            Plugin plugin{files, {}, {}, {}, 1000};
            files.content["request.json"] = requestText("first");
            plugin.frames(20);
            check(plugin.effects["first"] <= 1 && plugin.effects["foreign"] <= 1, "replacement: no request runs twice");
            bool foreignServed = true;
            for (const auto& id : files.removed) if (id == "foreign" && plugin.effects["foreign"] != 1) foreignServed = false;
            check(foreignServed, "replacement: a foreign request is never deleted before it was served");
        }
    }
    // Identity decisions.
    {
        FakeFiles files;
        std::string text;
        const auto path = kDirectory / "request.json";
        check(inspectRequest(files, path, kLimit, "a", text) == RequestOwner::Missing, "missing file");
        files.content["request.json"] = requestText("a");
        check(inspectRequest(files, path, kLimit, "a", text) == RequestOwner::Ours, "own file");
        check(inspectRequest(files, path, kLimit, "b", text) == RequestOwner::Other, "foreign file");
        for (const char* other : {"", "{", "[]", "{}", "{\"id\":1}", "null"}) {
            files.content["request.json"] = other;
            check(inspectRequest(files, path, kLimit, "a", text) == RequestOwner::Other, "text without this ID is foreign");
        }
        files.content["request.json"] = std::string(kLimit + 1, ' ');
        check(inspectRequest(files, path, kLimit, "a", text) == RequestOwner::Other, "an oversized file is foreign");
        files.fault = [](const std::string&, int) { return true; };
        check(inspectRequest(files, path, kLimit, "a", text) == RequestOwner::Unknown, "a read error decides nothing");
    }
    // The start-up signal: failures are repeated with growing pauses, one write at a time.
    {
        ConfirmedOnce signal;
        std::uint64_t now = 0;
        int writes = 0;
        for (; now < 600000 && !signal.done(); now += 100) {
            if (!signal.shouldStart(now)) continue;
            signal.started();
            check(!signal.shouldStart(now + 1000000), "no second write while one is running");
            signal.finished(++writes == 6, now);
        }
        check(signal.done() && writes == 6 && now >= 31000 && now < 32000, "failed signals wait 1, 2, 4, 8 and 16 s");
        check(!signal.shouldStart(now + 1000000), "a confirmed signal is not written again");
        ConfirmedOnce broken;
        writes = 0;
        for (now = 0; now < 600000; now += 100)
            if (broken.shouldStart(now)) { broken.started(); broken.finished(false, now); ++writes; }
        check(writes >= 20 && writes <= 25, "a lasting fault causes a bounded number of writes");
    }
    // UTF-8 truncation keeps the text writable as JSON.
    {
        const std::string text = "za\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87 \xE2\x82\xAC \xF0\x9F\x98\x80";
        for (std::size_t length = 0; length <= text.size() + 2; ++length) {
            const std::string cut = truncateUtf8(text, length);
            bool valid = true;
            try { (void)nlohmann::json(cut).dump(); } catch (...) { valid = false; }
            check(valid && cut.size() <= length && text.compare(0, cut.size(), cut) == 0, "truncated text is valid UTF-8");
        }
    }
    std::printf("Publication: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}