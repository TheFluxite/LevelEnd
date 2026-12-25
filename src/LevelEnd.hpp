#pragma once

#include <Geode/Geode.hpp>
#include <optional>

#include "Percent.hpp"

// Never write to a GJGameLevel or change what getCurrentPercent returns:
// those values are saved and sent to the leaderboards
namespace level_end {
    bool isSupported(GJGameLevel* level);
    percent::Display display();

    std::optional<double> get(GJGameLevel* level);
    void set(GJGameLevel* level, std::optional<double> end);

    // The game only saves whole percents
    void rememberBest(GJGameLevel* level, double exact);
    double bestToGameplay(GJGameLevel* level, int vanilla);

    // Can be called again after the end or the setting was changed
    void updateBest(GJGameLevel* level, cocos2d::CCNode* label, cocos2d::CCNode* fill, float maxWidth);
}
