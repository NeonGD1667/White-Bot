#include "FeatureListLayer.hpp"
#include "../features/FeatureManager.hpp"
void wbSyncFeatureToGlobal(std::string_view id, bool enabled);
#include <Geode/binding/CCMenuItemToggler.hpp>

FeatureListLayer* FeatureListLayer::create() {
    auto* ret = new FeatureListLayer();
    if (ret && ret->initAnchored(320.f, 280.f)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool FeatureListLayer::setup() {
    this->setTitle("White Bot – Features");

    auto win = m_mainLayer->getContentSize();

    m_scroll = ScrollLayer::create({win.width - 20.f, win.height - 60.f});
    m_scroll->setPosition({10.f, 10.f});
    m_mainLayer->addChild(m_scroll);

    m_content = CCNode::create();
    m_scroll->m_contentLayer->addChild(m_content);

    rebuild();
    return true;
}

void FeatureListLayer::rebuild() {
    m_content->removeAllChildren();

    float y = 0.f;
    constexpr float rowH = 28.f;
    constexpr float width = 280.f;

    // Group by category
    static const FeatureCategory order[] = {
        FeatureCategory::Bot,
        FeatureCategory::Practice,
        FeatureCategory::Input,
        FeatureCategory::Visual,
        FeatureCategory::Utility,
        FeatureCategory::Core,
        FeatureCategory::Render
    };

    auto catName = [](FeatureCategory c) -> const char* {
        switch (c) {
            case FeatureCategory::Bot: return "Bot";
            case FeatureCategory::Practice: return "Practice";
            case FeatureCategory::Input: return "Input";
            case FeatureCategory::Visual: return "Visual";
            case FeatureCategory::Utility: return "Utility";
            case FeatureCategory::Core: return "Core";
            case FeatureCategory::Render: return "Render";
            default: return "Other";
        }
    };

    for (auto cat : order) {
        bool hasAny = false;
        FeatureManager::get().forEachInCategory(cat, [&](Feature*){ hasAny = true; });
        if (!hasAny) continue;

        auto* title = CCLabelBMFont::create(catName(cat), "goldFont.fnt");
        title->setScale(0.45f);
        title->setAnchorPoint({0.f, 0.5f});
        title->setPosition({4.f, -y - 10.f});
        m_content->addChild(title);
        y += 22.f;

        FeatureManager::get().forEachInCategory(cat, [&](Feature* f) {
            auto* row = makeRow(f);
            row->setPosition({0.f, -y});
            m_content->addChild(row);
            y += rowH;
        });
        y += 6.f;
    }

    m_content->setContentSize({width, y + 10.f});
    m_scroll->m_contentLayer->setContentSize(m_content->getContentSize());
    m_scroll->moveToTop();
}

CCNode* FeatureListLayer::makeRow(Feature* feature) {
    auto* row = CCNode::create();
    row->setContentSize({280.f, 26.f});

    auto* label = CCLabelBMFont::create(std::string(feature->name()).c_str(), "bigFont.fnt");
    label->setScale(0.35f);
    label->setAnchorPoint({0.f, 0.5f});
    label->setPosition({8.f, 13.f});
    row->addChild(label);

    if (!feature->canToggle()) {
        auto* lock = CCLabelBMFont::create("on", "goldFont.fnt");
        lock->setScale(0.3f);
        lock->setPosition({250.f, 13.f});
        row->addChild(lock);
        return row;
    }

    // Use a simple button as toggle for maximum compatibility
    auto* btn = CCMenuItemExt::createToggler(
        CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
        CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
        [feature](CCMenuItemToggler* toggler) {
            // toggler->isToggled() is the NEW state after click in some versions;
            // we explicitly set from feature state after toggle.
            FeatureManager::get().toggle(feature->id());
            bool on = FeatureManager::get().isEnabled(feature->id());
            wbSyncFeatureToGlobal(feature->id(), on);
            toggler->toggle(on);
        }
    );
    btn->setScale(0.55f);
    btn->toggle(feature->isEnabled());
    btn->setPosition({250.f, 13.f});

    auto* menu = CCMenu::createWithItem(btn);
    menu->setPosition({0.f, 0.f});
    row->addChild(menu);

    return row;
}

void FeatureListLayer::onToggle(CCObject*) {}
void FeatureListLayer::onCloseBtn(CCObject*) { this->onClose(nullptr); }
