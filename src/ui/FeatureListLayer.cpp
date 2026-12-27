
#include "FeatureListLayer.hpp"
#include "../features/FeatureManager.hpp"

#include <string>
#include <string_view>

#include <Geode/binding/CCMenuItemToggler.hpp>

void wbSyncFeatureToGlobal(std::string_view id, bool enabled);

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

    auto* menu = CCMenu::createWithItem(btn);

    if (menu) {
        menu->setPosition({0.f, 0.f});
        row->addChild(menu);
    }

    return row;
}

void FeatureListLayer::onToggle(CCObject*) {
}

void FeatureListLayer::onCloseBtn(CCObject*) {
    this->onClose(nullptr);
}
