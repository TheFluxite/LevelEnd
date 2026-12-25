#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

class EndPopup : public geode::Popup {
public:
    // Adds the button that opens the popup. `onChange` may use `owner`, which
    // is kept alive while the popup is open.
    static void addButton(
        cocos2d::CCNode* menu, cocos2d::CCNode* owner, GJGameLevel* level, std::function<void()> onChange
    );

protected:
    geode::Ref<cocos2d::CCNode> m_owner;
    geode::Ref<GJGameLevel> m_level;
    std::function<void()> m_onChange;
    geode::TextInput* m_input = nullptr;
    cocos2d::CCLabelBMFont* m_preview = nullptr;
    geode::ListenerHandle m_settingsClosed;

    static EndPopup* create(cocos2d::CCNode* owner, GJGameLevel* level, std::function<void()> onChange);
    bool init(cocos2d::CCNode* owner, GJGameLevel* level, std::function<void()> onChange);

    void addSettingsButton();
    void change(std::optional<double> end);
    void refresh();
};
