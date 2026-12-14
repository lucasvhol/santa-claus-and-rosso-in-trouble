#pragma once

#include "core/config.hpp"

#include <string>
#include <vector>

namespace scit::core {

enum class FeatureCategory {
    VisualOnly = 0,
    Compatibility = 1,
    Accessibility = 2,
    GameplayAltering = 3,
    Experimental = 4,
};

struct FeatureDescriptor {
    std::string id;
    std::string name;
    FeatureCategory category;
    bool enabled = false;
};

struct LeaderboardStatus {
    bool leaderboard_compatible = true;
    std::string summary = "Clean (Vanilla-Compatible)";
    std::vector<std::string> blocking_features;
};

const char* FeatureCategoryToString(FeatureCategory c);
LeaderboardStatus EvaluateLeaderboardCompatibility(const ModConfig& cfg);

} // namespace scit::core
