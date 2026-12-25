// The same rules on a real Windows directory with real file locks.
#include "ipc/WindowsFiles.hpp"

#include <windows.h>

#include <cstdio>
#include <string>

using namespace devbridge::ipc;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
HANDLE open(const std::filesystem::path& path, DWORD share) {
    return CreateFileW(path.c_str(), GENERIC_READ, share, nullptr, OPEN_EXISTING, 0, nullptr);
}
}  // namespace

int main() {
    const auto directory = std::filesystem::temp_directory_path() /
        ("devbridge-ipc-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64()));
    std::filesystem::create_directories(directory);
    const auto request = directory / "request.json", response = directory / "response.json";
    const std::string mine = "{\"id\":\"mine\",\"command\":\"ping\"}", foreign = "{\"id\":\"foreign\",\"command\":\"ping\"}";
    WindowsFiles files;
    std::string text;
    const auto exists = [](const std::filesystem::path& path) { std::error_code ec; return std::filesystem::exists(path, ec); };

    check(files.read(request, 100, text) == ReadStatus::Missing, "missing file");
    check(files.read(directory / "none" / "request.json", 100, text) == ReadStatus::Missing, "missing directory");
    check(files.write(request, mine), "write");
    check(files.read(request, mine.size(), text) == ReadStatus::Ok && text == mine, "exact limit");
    check(files.read(request, mine.size() - 1, text) == ReadStatus::TooLarge && text == mine, "one byte over the limit");

    HANDLE lock = open(request, 0);
    check(files.read(request, 100, text) == ReadStatus::Unavailable, "an exclusive lock is not a missing file");
    check(publishResponse(files, directory, 100, "mine", "{}") == PublishResult::Retry && !exists(response),
          "nothing is published while the owner is unknown");
    check(removeAnsweredRequest(files, request, 100, "mine") == CleanupResult::Pending, "a locked request stays pending");
    CloseHandle(lock);

    lock = open(request, FILE_SHARE_READ);  // like ReadAllText: allows readers, forbids deletion
    check(publishResponse(files, directory, 100, "mine", "{\"ok\":true}") == PublishResult::CleanupPending && exists(response),
          "published, clean-up pending");
    CloseHandle(lock);
    check(removeAnsweredRequest(files, request, 100, "mine") == CleanupResult::Gone && !exists(request), "clean-up after the lock");

    files.write(request, foreign);
    check(files.removeIfUnchanged(request, 100, mine) == RemoveStatus::Changed && exists(request), "a foreign file is not deleted");
    check(publishResponse(files, directory, 100, "mine", "{}") == PublishResult::Abandoned && exists(request), "a foreign request survives");
    lock = open(request, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE);
    check(files.removeIfUnchanged(request, 100, foreign) == RemoveStatus::Removed, "deletion beside a sharing reader");
    CloseHandle(lock);
    check(!exists(request) && files.removeIfUnchanged(request, 100, foreign) == RemoveStatus::Missing, "deleted once");

    files.write(request, mine);
    lock = open(response, 0);
    check(publishResponse(files, directory, 100, "mine", "{}") == PublishResult::Retry && exists(request),
          "a locked response keeps the request and the result");
    CloseHandle(lock);
    check(publishResponse(files, directory, 100, "mine", "{\"ok\":1}") == PublishResult::Completed && !exists(request),
          "the same result is published afterwards");
    check(files.read(response, 100, text) == ReadStatus::Ok && text == "{\"ok\":1}", "complete response text");

    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    std::printf("WindowsFiles: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}