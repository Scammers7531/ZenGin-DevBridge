#pragma once

#include <string>
#include <string_view>

namespace devbridge::visual {

// Only logical asset basenames are passed to ZenGin's VDFS lookup.
inline bool validResourceName(std::string_view name) {
    if (name.size() < 3 || name.size() > 96) return false;
    const auto dot = name.find('.');
    if (dot == 0 || dot == std::string_view::npos || dot != name.rfind('.')) return false;
    for (char c : name.substr(0, dot)) {
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
    }
    std::string ext(name.substr(dot + 1));
    std::string stem(name.substr(0, dot));
    for (char& c : stem) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
        (stem.size() == 4 && (stem.substr(0, 3) == "COM" || stem.substr(0, 3) == "LPT") &&
         stem[3] >= '0' && stem[3] <= '9')) return false;
    for (char& c : ext) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    constexpr std::string_view allowed[] = {
        "MDL", "MDM", "MDH", "MMB", "MAN", "MDS", "MSB", "3DS", "MRM", "MSH",
        "TGA", "TEX", "WAV", "MP3", "DLS", "SGT", "PFX", "PPS", "ASC"
    };
    for (auto item : allowed) if (ext == item) return true;
    return false;
}

} // namespace devbridge::visual
