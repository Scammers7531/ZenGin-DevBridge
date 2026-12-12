#pragma once
// Portable checks of ZenGinDevBridge.config.json content (no engine, no file access).
// The loader in Plugin.ipp stays authoritative for validity; this layer only produces
// non-fatal warnings (unknown keys with a typo suggestion, enabled permission summary).

#include <string>
#include <vector>

namespace devbridge::protocol {

struct ConfigWarning {
    std::string code;        // "unknown_key"
    std::string key;
    std::string suggestion;  // closest known key, empty when none is close
};

const std::vector<std::string>& knownConfigKeys();
int editDistance(const std::string& a, const std::string& b);
std::vector<ConfigWarning> checkConfigKeys(const std::vector<std::string>& presentKeys);

}  // namespace devbridge::protocol
