#include "EndPopup.hpp"
#include "LevelEnd.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

static std::optional<double> validEnd(double end) {
    return end >= 1.0 && end < 100.0 ? std::optional(end) : std::nullopt;
}

void EndPopup::addButton(CCNode* menu, CCNode* owner, GJGameLevel* level, std::function<void()> onChange) {
    if (!menu) return log::warn("No menu found for the End button");

    auto sprite = CircleButtonSprite::create(
        CCLabelBMFont::create("End", "bigFont.fnt"), CircleBaseColor::Green, CircleBaseSize::Small
    );
    auto button = CCMenuItemExt::createSpriteExtra(sprite, [owner, level, onChange = std::move(onChange)](auto) {
        EndPopup::create(owner, level, onChange)->show();
    });
    button->setID("level-end-button"_spr);
    menu->addChild(button);
    menu->updateLayout();
}

EndPopup* EndPopup::create(CCNode* owner, GJGameLevel* level, std::function<void()> onChange) {
    auto ret = new EndPopup();
    if (ret->init(owner, level, std::move(onChange))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool EndPopup::init(CCNode* owner, GJGameLevel* level, std::function<void()> onChange) {
    if (!Popup::init(280.f, 190.f)) return false;
    m_owner = owner;
    m_level = level;
    m_onChange = std::move(onChange);
    this->setTitle("Level End");

    auto label = CCLabelBMFont::create("The gameplay ends at (%)", "bigFont.fnt");
    label->setScale(.4f);
    m_mainLayer->addChildAtPosition(label, Anchor::Top, { 0, -50 });

    m_input = TextInput::create(90.f, "100");
    m_input->setCommonFilter(CommonFilter::Float);
    m_input->setMaxCharCount(5);
    if (auto end = level_end::get(level)) m_input->setString(fmt::format("{:g}", *end));
    m_input->setCallback([this](std::string const& text) {
        this->change(validEnd(numFromString<double>(text).unwrapOr(0.0)));
    });
    m_mainLayer->addChildAtPosition(m_input, Anchor::Top, { 0, -78 });

    m_preview = CCLabelBMFont::create("", "goldFont.fnt");
    m_mainLayer->addChildAtPosition(m_preview, Anchor::Top, { 0, -112 });

    auto menu = CCMenu::create();
    menu->ignoreAnchorPointForPosition(false);
    menu->setContentSize({ 260.f, 40.f });
    menu->setLayout(RowLayout::create()->setGap(10.f));
    m_mainLayer->addChildAtPosition(menu, Anchor::Bottom, { 0, 40 });

    auto addAction = [this, menu](std::string const& text, char const* background, std::optional<double> end) {
        menu->addChild(CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create(text.c_str(), "goldFont.fnt", background, .8f),
            [this, end](auto) {
                m_input->setString(end ? fmt::format("{:g}", *end) : "");
                this->change(end);
            }
        ));
    };
    if (auto playLayer = PlayLayer::get()) {
        // Rounded down, so that the end is never after the player
        if (auto here = validEnd(std::floor(playLayer->getCurrentPercent() * 100.0) / 100.0)) {
            addAction(fmt::format("Use {:g}%", *here), "GJ_button_01.png", here);
        }
    }
    addAction("Reset", "GJ_button_06.png", std::nullopt);
    menu->updateLayout();

    this->addSettingsButton();
    this->refresh();
    return true;
}

void EndPopup::addSettingsButton() {
    auto sprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
    sprite->setScale(.5f);
    auto button = CCMenuItemExt::createSpriteExtra(sprite, [this](auto) {
        auto settings = openSettingsPopup(Mod::get(), false);
        if (!settings) return;
        m_settingsClosed = CloseEvent(settings).listen([this] {
            this->refresh();
            m_onChange();
        });
    });
    button->setID("settings-button"_spr);
    m_buttonMenu->addChildAtPosition(button, Anchor::TopRight, { -20, -20 });
}

void EndPopup::change(std::optional<double> end) {
    level_end::set(m_level, end);
    this->refresh();
    m_onChange();
}

void EndPopup::refresh() {
    std::string text = "No end set";
    if (level_end::get(m_level)) {
        int best = m_level->m_normalPercent.value();
        text = percent::show(
            fmt::format("Best: {}%", best), level_end::bestToGameplay(m_level, best), level_end::display()
        );
    }
    m_preview->setString(text.c_str());
    m_preview->limitLabelWidth(240.f, .6f, .1f);
}
