#include <Geode/Geode.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "EndPopup.hpp"
#include "LevelEnd.hpp"
#include "MegaHack.hpp"

using namespace geode::prelude;

static constexpr float MAX_BAR_LABEL_WIDTH = 160.f;

// The hooks find their nodes by the IDs from node-ids
static void runAfterNodeIDs(auto& self, std::string_view hook) {
    if (auto res = self.setHookPriorityAfterPost(hook, "geode.node-ids"); !res) {
        log::warn("Could not order hook {}: {}", hook, res.unwrapErr());
    }
}

// For layouts with one bar for each mode
static void updateModeBars(CCNode* layer, GJGameLevel* level, std::string_view labelID, std::string_view barID) {
    for (std::string_view mode : { "normal", "practice" }) {
        auto bar = layer->getChildByIDRecursive(fmt::format("{}-{}", mode, barID));
        level_end::updateBest(
            level, layer->getChildByIDRecursive(fmt::format("{}-{}", mode, labelID)),
            bar ? bar->getChildByType<CCSprite>(0) : nullptr, MAX_BAR_LABEL_WIDTH
        );
    }
}

class $modify(EndPlayLayer, PlayLayer) {
    struct Fields {
        std::optional<double> end;
    };

    static void onModify(auto& self) {
        runAfterNodeIDs(self, "PlayLayer::showNewBest");
        // After Mega Hack has written its accurate percent
        (void)self.setHookPriorityPost("PlayLayer::updateProgressbar", Priority::Last);
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        m_fields->end = level_end::get(level);
        return PlayLayer::init(level, dontCreateObjects);
    }

    void refreshEnd() {
        m_fields->end = level_end::get(m_level);
        this->updateProgressbar();
        mega_hack::refreshLabels();
    }

    void showGameplay(CCLabelBMFont* label, double gameplay) {
        label->setString(percent::show(label->getString(), gameplay, level_end::display()).c_str());
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        auto end = m_fields->end;
        if (!end || level_end::display() == percent::Display::VanillaOnly) return;

        auto gameplay = percent::toGameplay(this->getCurrentPercent(), *end);
        if (m_progressFill) {
            auto width = m_progressWidth * static_cast<float>(gameplay) / 100.f;
            m_progressFill->setTextureRect({ 0, 0, width, m_progressHeight });
        }
        if (m_percentageLabel) this->showGameplay(m_percentageLabel, gameplay);
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
        auto end = m_fields->end;
        if (!end) return;

        // The newest popup is the last one
        CCLabelBMFont* label = nullptr;
        for (auto child : this->getChildrenExt()) {
            if (child->getZOrder() != 100) continue;
            if (auto found = typeinfo_cast<CCLabelBMFont*>(child->getChildByID("percentage-label"))) label = found;
        }
        if (!label) return;
        this->showGameplay(label, percent::toGameplay(this->getCurrentPercent(), *end));
        label->limitLabelWidth(260.f, label->getScale(), .1f);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto oldBest = m_level->m_normalPercent.value();
        auto exact = this->getCurrentPercent();
        PlayLayer::destroyPlayer(player, object);
        auto newBest = m_level->m_normalPercent.value();
        if (newBest > oldBest && newBest == static_cast<int>(exact)) level_end::rememberBest(m_level, exact);
    }
};

std::optional<double> mega_hack::currentEnd() {
    auto playLayer = static_cast<EndPlayLayer*>(PlayLayer::get());
    return playLayer ? playLayer->m_fields->end : std::nullopt;
}

class $modify(EndPauseLayer, PauseLayer) {
    static void onModify(auto& self) {
        runAfterNodeIDs(self, "PauseLayer::customSetup");
    }

    void customSetup() {
        PauseLayer::customSetup();
        auto playLayer = PlayLayer::get();
        if (!playLayer || !level_end::isSupported(playLayer->m_level)) return;

        this->updateBars(playLayer->m_level);
        EndPopup::addButton(this->getChildByIDRecursive("right-button-menu"), this, playLayer->m_level, [this] {
            auto playLayer = static_cast<EndPlayLayer*>(PlayLayer::get());
            if (!playLayer) return;
            playLayer->refreshEnd();
            this->updateBars(playLayer->m_level);
        });
    }

    void updateBars(GJGameLevel* level) {
        updateModeBars(this, level, "progress-label", "progress-bar");
        if (auto bar = this->getChildByIDRecursive("progress-bar")) {
            auto update = [&](char const* label, char const* fill) {
                level_end::updateBest(
                    level, this->getChildByIDRecursive(label), bar->getChildByID(fill), MAX_BAR_LABEL_WIDTH
                );
            };
            update("best-label", "best-bar");
            update("progress-label", "current-bar");
        }
    }
};

class $modify(EndLevelInfoLayer, LevelInfoLayer) {
    static void onModify(auto& self) {
        runAfterNodeIDs(self, "LevelInfoLayer::init");
        runAfterNodeIDs(self, "LevelInfoLayer::setupProgressBars");
    }

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (level_end::isSupported(level)) {
            EndPopup::addButton(this->getChildByID("left-side-menu"), this, level, [this] { this->updateBars(); });
        }
        return true;
    }

    void setupProgressBars() {
        LevelInfoLayer::setupProgressBars();
        if (level_end::isSupported(m_level)) this->updateBars();
    }

    void updateBars() {
        updateModeBars(this, m_level, "mode-percentage", "mode-bar");
    }
};

class $modify(LevelCell) {
    static void onModify(auto& self) {
        runAfterNodeIDs(self, "LevelCell::loadCustomLevelCell");
    }

    void loadCustomLevelCell() {
        LevelCell::loadCustomLevelCell();
        if (!level_end::get(m_level)) return;
        level_end::updateBest(m_level, m_mainLayer->getChildByID("percentage-label"), nullptr, 70.f);
    }
};
