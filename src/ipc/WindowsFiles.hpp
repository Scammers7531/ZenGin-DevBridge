#pragma once
// Windows implementation of the exchange-directory file operations. Worker threads only.

#include "ipc/Publication.hpp"

namespace devbridge::ipc {

class WindowsFiles final : public Files {
public:
    ReadStatus read(const std::filesystem::path& path, std::size_t limit, std::string& content) override;
    bool write(const std::filesystem::path& path, const std::string& content) override;
    bool replace(const std::filesystem::path& from, const std::filesystem::path& to) override;
    RemoveStatus removeIfUnchanged(const std::filesystem::path& path, std::size_t limit,
                                   const std::string& expected) override;
};

}  // namespace devbridge::ipc