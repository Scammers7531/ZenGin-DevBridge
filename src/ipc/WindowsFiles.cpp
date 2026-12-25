#include "ipc/WindowsFiles.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>

namespace devbridge::ipc {
namespace {

class Handle {
public:
    explicit Handle(HANDLE value) : value_(value) {}
    ~Handle() { if (value_ != INVALID_HANDLE_VALUE) CloseHandle(value_); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    explicit operator bool() const { return value_ != INVALID_HANDLE_VALUE; }
    HANDLE get() const { return value_; }

private:
    HANDLE value_;
};

HANDLE openShared(const std::filesystem::path& path, DWORD access) {
    return CreateFileW(path.c_str(), access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
}

bool lastErrorIsMissing() {
    const DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
}

// Reads up to limit + 1 bytes. False means a read error, not the end of the file.
bool readAll(HANDLE file, std::size_t limit, std::string& content) {
    content.clear();
    char buffer[4096];
    while (content.size() <= limit) {
        const DWORD wanted = static_cast<DWORD>(std::min(sizeof(buffer), limit + 1 - content.size()));
        DWORD received = 0;
        if (!ReadFile(file, buffer, wanted, &received, nullptr)) return false;
        if (received == 0) return true;
        content.append(buffer, received);
    }
    return true;
}

bool markForDeletion(HANDLE file) {
    // FILE_DISPOSITION_INFO_EX with POSIX semantics frees the name at once even while another
    // process still reads the file. Older systems and other file systems use the classic flag.
    struct { DWORD flags; } modern{0x1 | 0x2};  // DELETE | POSIX_SEMANTICS
    if (SetFileInformationByHandle(file, static_cast<FILE_INFO_BY_HANDLE_CLASS>(21), &modern, sizeof(modern)))
        return true;
    FILE_DISPOSITION_INFO classic{};
    classic.DeleteFile = TRUE;
    return SetFileInformationByHandle(file, FileDispositionInfo, &classic, sizeof(classic)) != FALSE;
}

}  // namespace

ReadStatus WindowsFiles::read(const std::filesystem::path& path, std::size_t limit, std::string& content) {
    content.clear();
    const Handle file(openShared(path, GENERIC_READ));
    if (!file) return lastErrorIsMissing() ? ReadStatus::Missing : ReadStatus::Unavailable;
    if (!readAll(file.get(), limit, content)) { content.clear(); return ReadStatus::Unavailable; }
    return content.size() > limit ? ReadStatus::TooLarge : ReadStatus::Ok;
}

bool WindowsFiles::write(const std::filesystem::path& path, const std::string& content) {
    const Handle file(CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                  nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file) return false;
    std::size_t done = 0;
    while (done < content.size()) {
        const DWORD part = static_cast<DWORD>(std::min<std::size_t>(content.size() - done, 1u << 20));
        DWORD written = 0;
        if (!WriteFile(file.get(), content.data() + done, part, &written, nullptr) || written == 0) return false;
        done += written;
    }
    return true;
}

bool WindowsFiles::replace(const std::filesystem::path& from, const std::filesystem::path& to) {
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
}

RemoveStatus WindowsFiles::removeIfUnchanged(const std::filesystem::path& path, std::size_t limit,
                                             const std::string& expected) {
    // The comparison and the deletion use one handle, so both concern the same file even when
    // another client replaces the name in between.
    const Handle file(openShared(path, GENERIC_READ | DELETE));
    if (!file) return lastErrorIsMissing() ? RemoveStatus::Missing : RemoveStatus::Unavailable;
    std::string content;
    if (!readAll(file.get(), limit, content)) return RemoveStatus::Unavailable;
    if (content != expected) return RemoveStatus::Changed;
    return markForDeletion(file.get()) ? RemoveStatus::Removed : RemoveStatus::Unavailable;
}

}  // namespace devbridge::ipc