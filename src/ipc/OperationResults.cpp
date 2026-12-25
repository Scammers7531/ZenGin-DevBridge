#include "ipc/OperationResults.hpp"

#include <utility>

namespace devbridge::ipc {

OperationLedger::Match OperationLedger::match(const std::string& id, const nlohmann::json& intent) const {
    const auto found = entries_.find(id);
    if (found == entries_.end()) return Match::New;
    return found->second.intent == intent ? Match::Same : Match::Conflict;
}

void OperationLedger::begin(const std::string& id, nlohmann::json intent) {
    if (entries_.find(id) == entries_.end()) order_.push_back(id);
    entries_[id] = Entry{std::move(intent), nullptr};
    while (order_.size() > capacity_) {
        entries_.erase(order_.front());
        order_.pop_front();
    }
}

void OperationLedger::store(const std::string& id, nlohmann::json result) {
    const auto found = entries_.find(id);
    if (found != entries_.end()) found->second.result = std::move(result);
}

const nlohmann::json* OperationLedger::result(const std::string& id) const {
    const auto found = entries_.find(id);
    return found == entries_.end() ? nullptr : &found->second.result;
}

void completeFailure(nlohmann::json& response) {
    if (!response.is_object()) return;
    const auto ok = response.find("ok");
    if (ok == response.end() || !ok->is_boolean() || ok->get<bool>()) return;
    const auto text = [&response](const char* key) {
        const auto found = response.find(key);
        return found != response.end() && found->is_string() ? found->get<std::string>() : std::string{};
    };
    if (text("error_code").empty()) {
        const std::string status = text("status");
        response["error_code"] = "operation_" + (status.empty() ? std::string("unconfirmed") : status);
    }
    if (text("error").empty()) {
        std::string detail = text("detail");
        if (detail.empty()) detail = text("reason");
        response["error"] = detail.empty() ? "the engine did not confirm the operation" :
            "the operation did not succeed: " + detail;
    }
}

}  // namespace devbridge::ipc
