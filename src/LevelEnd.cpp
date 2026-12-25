#include "LevelEnd.hpp"
#include "MegaHack.hpp"

#include <Geode/binding/GJGameLevel.hpp>

using namespace geode::prelude;

static auto s_display = percent::Display::VanillaFirst;

static percent::Display parseDisplay(std::string_view value) {
    if (value == "Accurate (Vanilla)") return percent::Display::AccurateFirst;
    if (value == "Accurate only") return percent::Display::AccurateOnly;
    if (value == "Vanilla only") return percent::Display::VanillaOnly;
    return percent::Display::VanillaFirst;
}

$on_mod(Loaded) {
    s_display = parseDisplay(Mod::get()->getSettingValue<std::string>("display"));
    listenForSettingChanges<std::string>("display", [](std::string const& value) {
        s_display = parseDisplay(value);
        mega_hack::refreshLabels();
    });
}

static std::string saveKey(std::string_view type, GJGameLevel* level) {
    int id = level->m_levelID.value();
    if (level->m_levelType == GJLevelType::Editor || id <= 0) {
        return fmt::format("{}-local-{}", type, std::string_view(level->m_levelName));
    }
    return fmt::format("{}-{}", type, id);
}

bool level_end::isSupported(GJGameLevel* level) {
    return level && level->m_levelType != GJLevelType::Main && !level->isPlatformer();
}

percent::Display level_end::display() {
    return s_display;
}

std::optional<double> level_end::get(GJGameLevel* level) {
    if (!isSupported(level)) return std::nullopt;
    auto end = Mod::get()->getSavedValue<double>(saveKey("end", level));
    return end > 0.0 ? std::optional(end) : std::nullopt;
}

void level_end::set(GJGameLevel* level, std::optional<double> end) {
    auto key = saveKey("end", level);
    if (end) Mod::get()->setSavedValue(key, *end);
    else Mod::get()->getSaveContainer().erase(key);
}

void level_end::rememberBest(GJGameLevel* level, double exact) {
    if (isSupported(level)) Mod::get()->setSavedValue(saveKey("best", level), exact);
}

double level_end::bestToGameplay(GJGameLevel* level, int vanilla) {
    auto end = get(level);
    if (!end) return vanilla;
    auto exact = Mod::get()->getSavedValue<double>(saveKey("best", level));
    return percent::toGameplay(static_cast<int>(exact) == vanilla ? exact : vanilla, *end);
}

void level_end::updateBest(GJGameLevel* level, CCNode* labelNode, CCNode* fillNode, float maxWidth) {
    auto label = typeinfo_cast<CCLabelBMFont*>(labelNode);
    if (!label) return;

    auto text = static_cast<CCString*>(label->getUserObject("vanilla-text"_spr));
    auto scale = static_cast<CCFloat*>(label->getUserObject("vanilla-scale"_spr));
    if (!text) {
        text = CCString::create(label->getString());
        scale = CCFloat::create(label->getScale());
        label->setUserObject("vanilla-text"_spr, text);
        label->setUserObject("vanilla-scale"_spr, scale);
    }

    std::string vanilla = text->getCString();
    auto found = percent::find(vanilla);
    if (!found) return;

    auto display = get(level) ? s_display : percent::Display::VanillaOnly;
    auto gameplay = bestToGameplay(level, static_cast<int>(found->value));
    label->setString(percent::show(vanilla, gameplay, display).c_str());
    label->limitLabelWidth(maxWidth, scale->getValue(), .1f);

    if (auto fill = typeinfo_cast<CCSprite*>(fillNode)) {
        auto shown = display == percent::Display::VanillaOnly ? found->value : gameplay;
        auto width = fill->getTexture()->getContentSize().width * static_cast<float>(shown) / 100.f;
        fill->setTextureRect({ 0, 0, width, fill->getTextureRect().size.height });
    }
}
