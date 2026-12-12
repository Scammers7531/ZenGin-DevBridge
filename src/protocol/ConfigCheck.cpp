#include "protocol/ConfigCheck.hpp"

#include <algorithm>

namespace devbridge::protocol {

const std::vector<std::string>& knownConfigKeys() {
    static const std::vector<std::string> keys = {
        "config_version", "exchange_directory", "allow_camera_control", "allow_scenario_start",
        "allow_player_control", "allow_menu_control", "allow_save_operations", "allow_dialogue_control",
        "allow_world_interactions", "allow_combat_control", "allow_test_setup", "allow_script_tracing",
        "test_setup_symbols", "scenario_dispatch"};
    return keys;
}

int editDistance(const std::string& a, const std::string& b) {
    std::vector<int> previous(b.size() + 1), current(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) previous[j] = static_cast<int>(j);
    for (size_t i = 1; i <= a.size(); ++i) {
        current[0] = static_cast<int>(i);
        for (size_t j = 1; j <= b.size(); ++j) {
            const int substitution = previous[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            current[j] = std::min({previous[j] + 1, current[j - 1] + 1, substitution});
        }
        std::swap(previous, current);
    }
    return previous[b.size()];
}

std::vector<ConfigWarning> checkConfigKeys(const std::vector<std::string>& presentKeys) {
    std::vector<ConfigWarning> warnings;
    for (const std::string& key : presentKeys) {
        const auto& known = knownConfigKeys();
        if (std::find(known.begin(), known.end(), key) != known.end()) continue;
        ConfigWarning warning{"unknown_key", key, {}};
        int best = 1 << 30;
        for (const std::string& candidate : known) {
            const int distance = editDistance(key, candidate);
            if (distance < best) { best = distance; warning.suggestion = candidate; }
        }
        // Only suggest when the typo is small relative to the name.
        if (best > 3 || best * 3 > static_cast<int>(key.size())) warning.suggestion.clear();
        warnings.push_back(std::move(warning));
    }
    return warnings;
}

}  // namespace devbridge::protocol
