#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/CCLabelBMFont.hpp>
#include <cstring>
#include <typeinfo>

#include "LevelEnd.hpp"
#include "MegaHack.hpp"

using namespace geode::prelude;

static bool s_enabled = true;
static std::vector<WeakRef<CCLabelBMFont>> s_labels;

// Only MSVC gives readable type names, the others keep them mangled
static constexpr auto STATUS_TYPE = GEODE_WINDOWS("mega::hacks::status::") GEODE_MACOS("4mega5hacks6status")
    GEODE_ANDROID("4mega5hacks6status") GEODE_IOS("4mega5hacks6status");

static bool isStatusLabel(CCLabelBMFont* label) {
    static std::type_info const* s_type = nullptr;
    auto& type = typeid(*label);
    if (&type == s_type) return true;
    if (!std::strstr(type.name(), STATUS_TYPE)) return false;
    s_type = &type;
    return true;
}

class $modify(StatusLabel, CCLabelBMFont) {
    struct Fields {
        std::array<percent::Tracker, 4> trackers;
        std::string vanilla;
        bool known = false;
    };

    // The overload with one parameter calls this one
    void setString(char const* text, bool needUpdateLabel) {
        // Every text in the game comes through here
        if (!text || !std::strchr(text, '%') || !isStatusLabel(this)) {
            return CCLabelBMFont::setString(text, needUpdateLabel);
        }

        auto fields = m_fields.self();
        fields->vanilla = text;
        if (!fields->known) {
            fields->known = true;
            std::erase_if(s_labels, [](auto& label) { return !label.valid(); });
            s_labels.emplace_back(this);
        }

        auto end = s_enabled ? mega_hack::currentEnd() : std::nullopt;
        if (!end) return CCLabelBMFont::setString(text, needUpdateLabel);

        double current = PlayLayer::get()->getCurrentPercent();
        auto shown = percent::showAll(fields->vanilla, *end, level_end::display(), [&](size_t index, double value) {
            return index < fields->trackers.size() && fields->trackers[index].isPercent(value, current);
        });
        CCLabelBMFont::setString(shown.c_str(), needUpdateLabel);
    }
};

void mega_hack::refreshLabels() {
    // Mega Hack only writes a label again once its own text changes
    for (auto& weak : s_labels) {
        if (auto label = weak.lock()) {
            auto text = static_cast<StatusLabel*>(label.data())->m_fields->vanilla;
            label->setString(text.c_str(), true);
        }
    }
}

$on_mod(Loaded) {
    s_enabled = Mod::get()->getSettingValue<bool>("mega-hack");
    listenForSettingChanges<bool>("mega-hack", [](bool value) {
        s_enabled = value;
        mega_hack::refreshLabels();
    });
}
