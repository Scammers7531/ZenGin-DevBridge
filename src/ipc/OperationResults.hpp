#pragma once
// Results of operations that a client may ask for again, and the common shape of a refusal.
// No engine dependencies.

#include "json.hpp"

#include <cstddef>
#include <deque>
#include <string>
#include <unordered_map>

namespace devbridge::ipc {

// Remembers what an operation ID was used for. Repeating the same intent returns the earlier
// result; using the ID for anything else is a conflict and never returns a foreign result.
class OperationLedger {
public:
    enum class Match { New, Same, Conflict };
    explicit OperationLedger(std::size_t capacity = 64) : capacity_(capacity) {}

    Match match(const std::string& id, const nlohmann::json& intent) const;
    void begin(const std::string& id, nlohmann::json intent);
    void store(const std::string& id, nlohmann::json result);
    const nlohmann::json* result(const std::string& id) const;
    std::size_t size() const { return entries_.size(); }

private:
    struct Entry { nlohmann::json intent, result; };
    std::size_t capacity_;
    std::unordered_map<std::string, Entry> entries_;
    std::deque<std::string> order_;
};

// Every response with ok=false names an error. Handlers that report a refused or unconfirmed
// operation only by its status get "operation_<status>". The prefix keeps these codes apart from
// "cancelled" and "timeout", which concern the request itself.
void completeFailure(nlohmann::json& response);

}  // namespace devbridge::ipc
