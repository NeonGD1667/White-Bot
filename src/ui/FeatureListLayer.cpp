
#include "FeatureListLayer.hpp"
#include "../includes.hpp"
#include "../features/FeatureManager.hpp"

#include <string>
#include <string_view>

#include <Geode/binding/CCMenuItemToggler.hpp>

void wbSyncFeatureToGlobal(std::string_view id, bool enabled);


namespace {
class AutoStraightFlySettingsLayer : public Popup {
    TextInput* m_strength = nullptr;

    bool setup() {
        setTitle("Auto Straight Fly");
        m_title->setScale(0.6f);

        auto* label = CCLabelBMFont::create("Strength (0.1 - 3.0)", "bigFont.fnt");
        label->setScale(0.38f);
        label->setPosition({m_size.width / 2.f, 92.f});
        m_mainLayer->addChild(label);

        float value = Mod::get()->getSavedValue<float>("auto_straight_fly_strength", 1.f);
        value = std::clamp(value, 0.1f, 3.0f);
        m_strength = TextInput::create(90.f, "Strength", "chatFont.fnt");
        if (!m_strength) return false;
        m_strength->setPosition({m_size.width / 2.f, 62.f});
        m_strength->setString(fmt::format("{:.2f}", value).c_str());
        m_strength->setFilter("0123456789.");
        m_strength->setMaxCharCount(5);
        m_strength->setCallback([this](std::string const&) {
            float parsed = geode::utils::numFromString<float>(m_strength->getString()).unwrapOr(1.f);
            Mod::get()->setSavedValue("auto_straight_fly_strength", std::clamp(parsed, 0.1f, 3.0f));
        });
        m_mainLayer->addChild(m_strength);

        auto* hint = CCLabelBMFont::create("Changes are saved automatically", "chatFont.fnt");
        hint->setScale(0.34f);
        hint->setOpacity(150);
        hint->setPosition({m_size.width / 2.f, 34.f});
        m_mainLayer->addChild(hint);
        return true;
    }

public:
    static AutoStraightFlySettingsLayer* create() {
        auto* ret = new AutoStraightFlySettingsLayer();
        if (ret && ret->init(230.f, 140.f) && ret->setup()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class AutoWaveSpamSettingsLayer : public Popup {
    TextInput* m_hold = nullptr;
    TextInput* m_release = nullptr;

    void saveHold() {
        int value = geode::utils::numFromString<int>(m_hold->getString()).unwrapOr(1);
        Mod::get()->setSavedValue("auto_wave_spam_hold", std::clamp(value, 1, 30));
    }

    void saveRelease() {
        int value = geode::utils::numFromString<int>(m_release->getString()).unwrapOr(1);
        Mod::get()->setSavedValue("auto_wave_spam_release", std::clamp(value, 1, 30));
    }

    bool setup() {
        setTitle("Auto Wave Spam");
        m_title->setScale(0.6f);

        auto* holdLabel = CCLabelBMFont::create("Hold Frames", "bigFont.fnt");
        holdLabel->setScale(0.38f);
        holdLabel->setPosition({m_size.width / 2.f, 126.f});
        m_mainLayer->addChild(holdLabel);

        m_hold = TextInput::create(80.f, "Frames", "chatFont.fnt");
        if (!m_hold) return false;
        m_hold->setPosition({m_size.width / 2.f, 103.f});
        m_hold->setString(std::to_string(std::clamp(
            static_cast<int>(Mod::get()->getSavedValue<int64_t>("auto_wave_spam_hold", 1)), 1, 30
        )).c_str());
        m_hold->setFilter("0123456789");
        m_hold->setMaxCharCount(2);
        m_hold->setCallback([this](std::string const&) { saveHold(); });
        m_mainLayer->addChild(m_hold);

        auto* releaseLabel = CCLabelBMFont::create("Release Frames", "bigFont.fnt");
        releaseLabel->setScale(0.38f);
        releaseLabel->setPosition({m_size.width / 2.f, 72.f});
        m_mainLayer->addChild(releaseLabel);

        m_release = TextInput::create(80.f, "Frames", "chatFont.fnt");
        if (!m_release) return false;
        m_release->setPosition({m_size.width / 2.f, 49.f});
        m_release->setString(std::to_string(std::clamp(
            static_cast<int>(Mod::get()->getSavedValue<int64_t>("auto_wave_spam_release", 1)), 1, 30
        )).c_str());
        m_release->setFilter("0123456789");
        m_release->setMaxCharCount(2);
        m_release->setCallback([this](std::string const&) { saveRelease(); });
        m_mainLayer->addChild(m_release);

        auto* hint = CCLabelBMFont::create("Changes are saved automatically", "chatFont.fnt");
        hint->setScale(0.32f);
        hint->setOpacity(150);
        hint->setPosition({m_size.width / 2.f, 25.f});
        m_mainLayer->addChild(hint);
        return true;
    }

public:
    static AutoWaveSpamSettingsLayer* create() {
        auto* ret = new AutoWaveSpamSettingsLayer();
        if (ret && ret->init(230.f, 175.f) && ret->setup()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
} // namespace

FeatureListLayer* FeatureListLayer::create() {
    auto* ret = new FeatureListLayer();

    if (ret && ret->init(320.f, 280.f) && ret->initMenu()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool FeatureListLayer::initMenu() {
    this->setTitle("White Bot - Features");

    auto win = m_mainLayer->getContentSize();

    m_scroll = ScrollLayer::create({
        win.width - 20.f,
        win.height - 60.f
    });

    if (!m_scroll) {
        return false;
    }

    m_scroll->setPosition({10.f, 10.f});
    m_mainLayer->addChild(m_scroll);

    m_content = CCNode::create();

    if (!m_content) {
        return false;
    }

    m_scroll->m_contentLayer->addChild(m_content);

    rebuild();
    return true;
}

void FeatureListLayer::rebuild() {
    if (!m_content || !m_scroll) {
        return;
    }

    m_content->removeAllChildren();

    float y = 0.f;

    constexpr float rowH = 28.f;
    constexpr float width = 280.f;

    // Group by category
    static constexpr FeatureCategory order[] = {
        FeatureCategory::Bot,
        FeatureCategory::Practice,
        FeatureCategory::Input,
        FeatureCategory::Visual,
        FeatureCategory::Utility,
        FeatureCategory::Core,
        FeatureCategory::Render
    };

    auto catName = [](FeatureCategory category) -> const char* {
        switch (category) {
            case FeatureCategory::Bot:      return "Bot";
            case FeatureCategory::Practice: return "Practice";
            case FeatureCategory::Input:    return "Input";
            case FeatureCategory::Visual:   return "Visual";
            case FeatureCategory::Utility:  return "Utility";
            case FeatureCategory::Core:     return "Core";
            case FeatureCategory::Render:   return "Render";
            default:                       return "Other";
        }
    };

    for (auto category : order) {
        bool hasAny = false;

        FeatureManager::get().forEachInCategory(
            category,
            [&](Feature*) {
                hasAny = true;
            }
        );

        if (!hasAny) {
            continue;
        }

        auto* title = CCLabelBMFont::create(
            catName(category),
            "goldFont.fnt"
        );

        if (title) {
            title->setScale(0.45f);
            title->setAnchorPoint({0.f, 0.5f});
            title->setPosition({4.f, -y - 10.f});
            m_content->addChild(title);
        }

        y += 22.f;

        FeatureManager::get().forEachInCategory(
            category,
            [&](Feature* feature) {
                if (!feature) {
                    return;
                }

                auto* row = makeRow(feature);

                if (!row) {
                    return;
                }

                row->setPosition({0.f, -y});
                m_content->addChild(row);

                y += rowH;
            }
        );

        y += 6.f;
    }

    m_content->setContentSize({width, y + 10.f});

    m_scroll->m_contentLayer->setContentSize(
        m_content->getContentSize()
    );

    m_scroll->moveToTop();
}

CCNode* FeatureListLayer::makeRow(Feature* feature) {
    if (!feature) {
        return nullptr;
    }

    auto* row = CCNode::create();

    if (!row) {
        return nullptr;
    }

    row->setContentSize({280.f, 26.f});

    auto* label = CCLabelBMFont::create(
        std::string(feature->name()).c_str(),
        "bigFont.fnt"
    );

    if (label) {
        label->setScale(0.35f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({8.f, 13.f});
        row->addChild(label);
    }

    if (!feature->canToggle()) {
        auto* lock = CCLabelBMFont::create("on", "goldFont.fnt");

        if (lock) {
            lock->setScale(0.3f);
            lock->setPosition({250.f, 13.f});
            row->addChild(lock);
        }

        return row;
    }

    auto* onSprite = CCSprite::createWithSpriteFrameName(
        "GJ_checkOn_001.png"
    );

    auto* offSprite = CCSprite::createWithSpriteFrameName(
        "GJ_checkOff_001.png"
    );

    if (!onSprite || !offSprite) {
        return row;
    }

    auto* btn = CCMenuItemExt::createToggler(
        onSprite,
        offSprite,
        [feature](CCMenuItemToggler* toggler) {
            if (!feature || !toggler) {
                return;
            }

            FeatureManager::get().toggle(feature->id());

            const bool enabled =
                FeatureManager::get().isEnabled(feature->id());

            wbSyncFeatureToGlobal(feature->id(), enabled);

            toggler->toggle(enabled);
        }
    );

    if (!btn) {
        return row;
    }

    btn->setScale(0.55f);
    btn->toggle(feature->isEnabled());
    btn->setPosition({250.f, 13.f});

    auto* menu = CCMenu::create();
    if (menu) {
        menu->setPosition({0.f, 0.f});
        menu->addChild(btn);

        const auto id = feature->id();
        if (id == "auto-straight-fly" || id == "auto-wave-spam") {
            auto* settingsSprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
            if (settingsSprite) {
                auto* settingsBtn = CCMenuItemSpriteExtra::create(
                    settingsSprite, this, menu_selector(FeatureListLayer::onConfigure)
                );
                if (settingsBtn) {
                    settingsBtn->setTag(id == "auto-straight-fly" ? 1 : 2);
                    settingsBtn->setScale(0.48f);
                    settingsBtn->setPosition({210.f, 13.f});
                    menu->addChild(settingsBtn);
                }
            }
        }

        row->addChild(menu);
    }

    return row;
}

void FeatureListLayer::onConfigure(CCObject* sender) {
    auto* node = typeinfo_cast<CCNode*>(sender);
    if (!node) return;

    if (node->getTag() == 1) {
        if (auto* popup = AutoStraightFlySettingsLayer::create())
            popup->show();
    } else if (node->getTag() == 2) {
        if (auto* popup = AutoWaveSpamSettingsLayer::create())
            popup->show();
    }
}

void FeatureListLayer::onToggle(CCObject*) {
}

void FeatureListLayer::onCloseBtn(CCObject*) {
    this->onClose(nullptr);
}
