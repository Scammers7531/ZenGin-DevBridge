#pragma once
// Publication of one response through the exchange directory.
//
// The engine effect of a request happens before its response is written. From then on only the
// response and the clean-up may be repeated, never the request. A file that cannot be read right
// now is therefore a separate answer: it proves neither that the request is gone nor that another
// client owns the file. No engine dependencies; all functions with file access run in workers.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace devbridge::ipc {

enum class ReadStatus { Ok, Missing, TooLarge, Unavailable };
enum class RemoveStatus { Removed, Missing, Changed, Unavailable };

class Files {
public:
    virtual ~Files() = default;
    // Reads a whole file. For TooLarge the content is the first limit + 1 bytes.
    virtual ReadStatus read(const std::filesystem::path& path, std::size_t limit, std::string& content) = 0;
    virtual bool write(const std::filesystem::path& path, const std::string& content) = 0;
    virtual bool replace(const std::filesystem::path& from, const std::filesystem::path& to) = 0;
    // Deletes exactly the file whose content (up to limit + 1 bytes) equals expected. A file that
    // another client put in its place in the meantime is never deleted.
    virtual RemoveStatus removeIfUnchanged(const std::filesystem::path& path, std::size_t limit,
                                           const std::string& expected) = 0;
};

enum class RequestOwner { Ours, Missing, Other, Unknown };
RequestOwner inspectRequest(Files& files, const std::filesystem::path& request, std::size_t limit,
                            const std::string& id, std::string& content);

enum class CleanupResult { Gone, Pending };
CleanupResult removeAnsweredRequest(Files& files, const std::filesystem::path& request,
                                    std::size_t limit, const std::string& id);

enum class PublishResult {
    Completed,       // response visible, request gone
    CleanupPending,  // response visible, the request file may still exist
    Abandoned,       // the request was withdrawn or replaced; nothing was published
    Retry            // nothing was decided; keep the response and try again
};
PublishResult publishResponse(Files& files, const std::filesystem::path& directory,
                              std::size_t limit, const std::string& id, const std::string& payload);

// Doubles the delay up to a limit, so a lasting fault does not flood the workers.
class RetryDelay {
public:
    RetryDelay(std::uint64_t firstMs, std::uint64_t maximumMs) : first_(firstMs), maximum_(maximumMs) {}
    void failed(std::uint64_t nowMs);
    void reset() { delay_ = 0; dueAt_ = 0; }
    bool due(std::uint64_t nowMs) const { return delay_ == 0 || nowMs >= dueAt_; }

private:
    std::uint64_t first_, maximum_, delay_ = 0, dueAt_ = 0;
};

// Owned by the game thread. A new request may be read only in the idle state.
class PublicationState {
public:
    enum class Work { None, Publish, CleanUp };
    void responseReady(std::string id);
    Work next(std::uint64_t nowMs) const;
    void workFailed(std::uint64_t nowMs) { retry_.failed(nowMs); }  // the job could not even start
    void published(PublishResult result, std::uint64_t nowMs);
    void cleaned(CleanupResult result, std::uint64_t nowMs);
    bool idle() const { return phase_ == Phase::Idle; }
    bool cleaningUp() const { return phase_ == Phase::CleanUp; }
    const std::string& id() const { return id_; }

private:
    enum class Phase { Idle, Publish, CleanUp };
    void finish();
    Phase phase_ = Phase::Idle;
    std::string id_;
    RetryDelay retry_{200, 2000};
};

// One start-up signal: at most one write at a time, repeated until one succeeds.
class ConfirmedOnce {
public:
    bool shouldStart(std::uint64_t nowMs) const { return !done_ && !running_ && retry_.due(nowMs); }
    void started() { running_ = true; }
    void finished(bool succeeded, std::uint64_t nowMs);
    bool running() const { return running_; }
    bool done() const { return done_; }

private:
    bool running_ = false, done_ = false;
    RetryDelay retry_{1000, 30000};
};

// Cuts UTF-8 text without splitting a character; a split one could not be written as JSON.
std::string truncateUtf8(const std::string& text, std::size_t maximumBytes);

}  // namespace devbridge::ipc