#include "ipc/Publication.hpp"

#include "json.hpp"

#include <algorithm>
#include <utility>

namespace devbridge::ipc {

RequestOwner inspectRequest(Files& files, const std::filesystem::path& request, std::size_t limit,
                            const std::string& id, std::string& content) {
    switch (files.read(request, limit, content)) {
    case ReadStatus::Missing: return RequestOwner::Missing;
    case ReadStatus::TooLarge: return RequestOwner::Other;  // never accepted, so never ours
    case ReadStatus::Unavailable: return RequestOwner::Unknown;
    case ReadStatus::Ok: break;
    }
    // The content is complete here, so text that is no request with this ID belongs to someone else.
    const auto value = nlohmann::json::parse(content, nullptr, false);
    if (!value.is_object()) return RequestOwner::Other;
    const auto field = value.find("id");
    return field != value.end() && field->is_string() && field->get_ref<const std::string&>() == id ?
        RequestOwner::Ours : RequestOwner::Other;
}

CleanupResult removeAnsweredRequest(Files& files, const std::filesystem::path& request,
                                    std::size_t limit, const std::string& id) {
    std::string content;
    switch (inspectRequest(files, request, limit, id, content)) {
    case RequestOwner::Missing:
    case RequestOwner::Other: return CleanupResult::Gone;
    case RequestOwner::Unknown: return CleanupResult::Pending;
    case RequestOwner::Ours: break;
    }
    // Changed is not proof that the file is foreign; the next attempt reads its ID again.
    const RemoveStatus removed = files.removeIfUnchanged(request, limit, content);
    return removed == RemoveStatus::Removed || removed == RemoveStatus::Missing ?
        CleanupResult::Gone : CleanupResult::Pending;
}

PublishResult publishResponse(Files& files, const std::filesystem::path& directory,
                              std::size_t limit, const std::string& id, const std::string& payload) {
    const auto request = directory / "request.json";
    std::string content;
    switch (inspectRequest(files, request, limit, id, content)) {
    case RequestOwner::Missing:
    case RequestOwner::Other: return PublishResult::Abandoned;
    case RequestOwner::Unknown: return PublishResult::Retry;
    case RequestOwner::Ours: break;
    }
    const auto temporary = directory / "response.tmp";
    if (!files.write(temporary, payload) || !files.replace(temporary, directory / "response.json"))
        return PublishResult::Retry;
    return removeAnsweredRequest(files, request, limit, id) == CleanupResult::Gone ?
        PublishResult::Completed : PublishResult::CleanupPending;
}

void RetryDelay::failed(std::uint64_t nowMs) {
    delay_ = delay_ == 0 ? first_ : std::min(delay_ * 2, maximum_);
    dueAt_ = nowMs + delay_;
}

void PublicationState::responseReady(std::string id) {
    phase_ = Phase::Publish;
    id_ = std::move(id);
    retry_.reset();
}

PublicationState::Work PublicationState::next(std::uint64_t nowMs) const {
    if (phase_ == Phase::Idle || !retry_.due(nowMs)) return Work::None;
    return phase_ == Phase::Publish ? Work::Publish : Work::CleanUp;
}

void PublicationState::published(PublishResult result, std::uint64_t nowMs) {
    if (phase_ != Phase::Publish) return;
    switch (result) {
    case PublishResult::Completed:
    case PublishResult::Abandoned: finish(); break;
    case PublishResult::CleanupPending:
        phase_ = Phase::CleanUp;
        retry_.reset();
        retry_.failed(nowMs);
        break;
    case PublishResult::Retry: retry_.failed(nowMs); break;
    }
}

void PublicationState::cleaned(CleanupResult result, std::uint64_t nowMs) {
    if (phase_ != Phase::CleanUp) return;
    if (result == CleanupResult::Gone) finish();
    else retry_.failed(nowMs);
}

void PublicationState::finish() {
    phase_ = Phase::Idle;
    id_.clear();
    retry_.reset();
}

void ConfirmedOnce::finished(bool succeeded, std::uint64_t nowMs) {
    running_ = false;
    if (succeeded) done_ = true;
    else retry_.failed(nowMs);
}

std::string truncateUtf8(const std::string& text, std::size_t maximumBytes) {
    if (text.size() <= maximumBytes) return text;
    std::size_t end = maximumBytes;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    return text.substr(0, end);
}

}  // namespace devbridge::ipc