#include "wb_tab_menu.hpp"
#include "record_layer.hpp"
#include "game_ui.hpp"
#include "load_macro_layer.hpp"
#include "save_macro_layer.hpp"
#include "render_settings_layer.hpp"
#include "render_presets_layer.hpp"
#include "FeatureListLayer.hpp"
#include "macro_editor.hpp"
#include "gpu_check.hpp"
#include "render_queue.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include "macro_index_popup.hpp"
#include "macro_timeline_layer.hpp"
#include "noclip_settings_layer.hpp"
#include "trajectory_settings_layer.hpp"
#include "mirror_settings_layer.hpp"
#include "clickbot_layer.hpp"
#include "autoclicker_settings_layer.hpp"
#include "fake_taps_settings_layer.hpp"
#include "autosave_settings_layer.hpp"
#include "pathfinder_settings_layer.hpp"
#include "auto_swift_click_settings_layer.hpp"
#include "swift_click_settings_layer.hpp"
#include "rgb_effect.hpp"

#include "../features/FeatureManager.hpp"
#include "../renderer/renderer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace geode::prelude;

// Plus action ids
enum PlusId : int {
    PlusNone = 0,
    PlusNoclip = 1,
    PlusTrajectory = 2,
    PlusClickbot = 3,
    PlusAutoclicker = 4,
    PlusFakeTaps = 5,
    PlusMirror = 6,
    PlusAutosave = 7,
    PlusPathfinder = 8,
    PlusSwift = 9,
    PlusAutoSwift = 10,
    PlusRenderSettings = 11,
    PlusGeode = 12,
    PlusFeatures = 13,
};

namespace {

constexpr char const* kTabNames[] = {
    "Record",
    "Settings",
    "Render",
    "Render Set.",
    "Index",
    "Animation"
};

// CCSprite* is required by CCMenuItemSpriteExtra::create.
// An empty holder keeps the background and label from being stretched.
CCSprite* makeTabLabel(char const* text, bool active) {
    auto* holder = CCSprite::create();
    if (!holder) return nullptr;
    holder->setContentSize({86.f, 22.f});

    if (auto* box = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80})) {
        box->setScale(0.2f);
        box->setContentSize({86.f / 0.2f, 22.f / 0.2f});
        box->setColor(active ? ccc3(135, 215, 255) : ccc3(218, 224, 235));
        box->setPosition({43.f, 11.f});
        holder->addChild(box);
    }

    if (auto* lbl = CCLabelBMFont::create(text, "bigFont.fnt")) {
        lbl->limitLabelWidth(76.f, 0.34f, 0.1f);
        lbl->setColor(active ? ccc3(20, 30, 45) : ccc3(80, 92, 115));
        lbl->setPosition({43.f, 11.f});
        holder->addChild(lbl, 1);
    }

    return holder;
}

// Dark text for labels sitting on the white theme; button captions stay as they are
void darkenLabels(CCNode* node) {
    if (!node || !node->getChildren()) return;
    for (auto* child : CCArrayExt<CCNode*>(node->getChildren())) {
        if (typeinfo_cast<CCMenuItem*>(child)) continue;
        if (auto* label = typeinfo_cast<CCLabelBMFont*>(child)) {
            if (std::string_view(label->getFntFile()) != "goldFont.fnt")
                label->setColor(ccc3(40, 48, 66));
            continue;
        }
        darkenLabels(child);
    }
}

CCMenuItemToggler* makeToggle(
    CCObject* target,
    SEL_MenuHandler sel,
    bool on,
    char const* id
) {
    auto* off = CCSprite::createWithSpriteFrameName(
        "GJ_checkOff_001.png"
    );

    auto* onSpr = CCSprite::createWithSpriteFrameName(
        "GJ_checkOn_001.png"
    );

    if (!off || !onSpr) {
        return nullptr;
    }

    off->setScale(0.5f);
    onSpr->setScale(0.5f);

    auto* toggle = CCMenuItemToggler::create(
        off,
        onSpr,
        target,
        sel
    );

    if (!toggle) {
        return nullptr;
    }

    toggle->setID(id);
    toggle->toggle(on);

    return toggle;
}

ccColor3B settingColor(
    char const* key,
    ccColor3B fallback
) {
    try {
        return Mod::get()->getSettingValue<ccColor3B>(key);
    } catch (...) {
        return fallback;
    }
}

} // namespace

// -------------------- NineSlice glow slides --------------------

WbGlowSlide* WbGlowSlide::create(
    ccColor3B color,
    CCSize size,
    float speed,
    float fadePeriod
) {
    auto* node = new WbGlowSlide();

    if (node && node->init(color, size, speed, fadePeriod)) {
        node->autorelease();
        return node;
    }

    CC_SAFE_DELETE(node);
    return nullptr;
}

bool WbGlowSlide::init(
    ccColor3B color,
    CCSize size,
    float speed,
    float fadePeriod
) {
    if (!CCNode::init()) {
        return false;
    }

    m_baseSize = size;
    m_size = size;

    m_fadePeriod = std::max(0.4f, fadePeriod);
    m_fadeT = static_cast<float>(std::rand() % 1000) / 1000.f;
    m_morphT = static_cast<float>(std::rand() % 1000) / 1000.f;

    m_morphPeriod =
        2.4f + static_cast<float>(std::rand() % 180) / 100.f;

    m_morphAmount =
        0.22f + static_cast<float>(std::rand() % 16) / 100.f;

    m_slice = CCScale9Sprite::create(
        "square02b_001.png",
        {0, 0, 80, 80}
    );

    if (!m_slice) {
        m_slice = CCScale9Sprite::create("GJ_square02.png");
    }

    if (m_slice) {
        m_slice->setContentSize(size);
        m_slice->setColor(color);
        m_slice->setOpacity(m_peakOpacity);
        m_slice->setAnchorPoint({0.5f, 0.5f});

        // Keep normal alpha blending for SDK compatibility.
        addChild(m_slice);
    }

    float angle =
        static_cast<float>(std::rand() % 360) *
        3.14159265f / 180.f;

    m_vel = ccp(
        std::cos(angle) * speed,
        std::sin(angle) * speed
    );

    scheduleUpdate();
    return true;
}

void WbGlowSlide::update(float dt) {
    constexpr float kTau = 6.2831853f;

    m_fadeT += dt / m_fadePeriod;

    if (m_fadeT > 1.f) {
        m_fadeT -= std::floor(m_fadeT);
    }

    float wave =
        0.5f + 0.5f * std::sin(m_fadeT * kTau);

    float alpha = 0.15f + 0.85f * wave;

    m_morphT += dt / m_morphPeriod;

    if (m_morphT > 1.f) {
        m_morphT -= std::floor(m_morphT);
    }

    float mx = std::sin(m_morphT * kTau);
    float my = std::sin(m_morphT * kTau + 1.7f);

    float sx = 1.f + m_morphAmount * mx;
    float sy = 1.f + m_morphAmount * my * 0.85f;

    m_size = CCSize{
        m_baseSize.width * sx,
        m_baseSize.height * sy
    };

    if (m_slice) {
        m_slice->setContentSize(m_size);
        m_slice->setOpacity(
            static_cast<GLubyte>(m_peakOpacity * alpha)
        );

        setScaleX(1.f + 0.04f * my);
        setScaleY(1.f + 0.04f * mx);
    }

    auto position = getPosition();

    position.x += m_vel.x * dt;
    position.y += m_vel.y * dt;

    float halfW = m_size.width * 0.5f * getScaleX();
    float halfH = m_size.height * 0.5f * getScaleY();

    float minX = m_bounds.origin.x + halfW;
    float maxX = m_bounds.origin.x + m_bounds.size.width - halfW;
    float minY = m_bounds.origin.y + halfH;
    float maxY = m_bounds.origin.y + m_bounds.size.height - halfH;

    if (position.x < minX) {
        position.x = minX;
        m_vel.x = std::fabs(m_vel.x);
    }

    if (position.x > maxX) {
        position.x = maxX;
        m_vel.x = -std::fabs(m_vel.x);
    }

    if (position.y < minY) {
        position.y = minY;
        m_vel.y = std::fabs(m_vel.y);
    }

    if (position.y > maxY) {
        position.y = maxY;
        m_vel.y = -std::fabs(m_vel.y);
    }

    m_vel.x += std::sin(position.y * 0.015f) * 12.f * dt;
    m_vel.y += std::cos(position.x * 0.015f) * 12.f * dt;

    float speed = std::sqrt(
        m_vel.x * m_vel.x +
        m_vel.y * m_vel.y
    );

    constexpr float maxSpeed = 100.f;

    if (speed > maxSpeed) {
        m_vel.x = m_vel.x / speed * maxSpeed;
        m_vel.y = m_vel.y / speed * maxSpeed;
    }

    setPosition(position);
}

// -------------------- Menu layer --------------------

WbTabMenuLayer* WbTabMenuLayer::create() {
    auto* ret = new WbTabMenuLayer();

    if (ret && ret->initMenu()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

void WbTabMenuLayer::openMenu(CCObject*) {
    if (auto* layer = create()) {
        layer->show();
    }
}

bool WbTabMenuLayer::initMenu() {
    if (!geode::Popup::init(
        560.f,
        340.f,
        "GJ_square02.png"
    )) {
        return false;
    }

    setTitle("White Bot");

    if (m_closeBtn) {
        m_closeBtn->setScale(0.65f);
    }

    auto const win = CCDirector::get()->getWinSize();
    float const fit = std::min({1.f, (win.width - 12.f) / m_size.width, (win.height - 12.f) / m_size.height});
    m_noElasticity = true; // the open animation would reset the scale
    m_mainLayer->setScale(fit);

    applyMenuChrome();

    // White theme: a white sheet replaces the textured background
    m_bgSprite->setVisible(false);
    if (auto* sheet = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80})) {
        sheet->setContentSize(m_size);
        sheet->setColor(ccc3(255, 255, 255));
        sheet->setPosition(m_size / 2);
        m_mainLayer->addChild(sheet, -2);
    }

    // One full-width content card under the tab bar
    if (auto* panel = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80})) {
        panel->setScale(0.25f);
        panel->setContentSize({540.f / 0.25f, 248.f / 0.25f});
        panel->setColor(ccc3(232, 236, 243));
        panel->setOpacity(240);
        panel->setPosition({m_size.width / 2, 154.f});
        m_mainLayer->addChild(panel, 0);
    }

    // Status bar, refreshed whenever a tab is selected
    if (auto* status = CCLabelBMFont::create(" ", "bigFont.fnt")) {
        status->setID("wb-status");
        status->setColor(ccc3(35, 105, 170));
        status->setPosition({m_size.width / 2, 17.f});
        m_mainLayer->addChild(status, 2);
    }

    // Glow layer
    m_glowLayer = CCNode::create();

    if (!m_glowLayer) {
        return false;
    }

    m_glowLayer->setID("wb-glow-layer");

    auto* mask = CCScale9Sprite::create(
        "square02b_001.png",
        {0, 0, 80, 80}
    );

    if (mask) {
        mask->setContentSize({
            m_size.width - 100.f,
            m_size.height - 24.f
        });

        mask->setPosition({
            (m_size.width - 100.f) * 0.5f + 8.f,
            m_size.height * 0.5f
        });

        mask->setOpacity(255);
        mask->setID("wb-glow-mask");
    }

    if (auto* clip = CCClippingNode::create()) {
        if (mask) {
            clip->setStencil(mask);
        }

        clip->setAlphaThreshold(0.05f);
        clip->addChild(m_glowLayer);
        clip->setID("wb-glow-clip");

        m_mainLayer->addChild(clip, -1);
    } else {
        m_mainLayer->addChild(m_glowLayer, -1);
    }

    spawnGlowSlides();

    m_content = CCNode::create();

    if (!m_content) {
        return false;
    }

    m_content->setContentSize(m_mainLayer->getContentSize());
    m_content->setScale(0.84f);
    m_content->setPosition({53.f, 17.f});
    m_mainLayer->addChild(m_content, 1);

    buildSideTabs();
    selectTab(WbTab::Record);

    bool glowOn = true;

    try {
        glowOn = Mod::get()->getSettingValue<bool>(
            "menu_glow_enabled"
        );
    } catch (...) {
        glowOn = Mod::get()->getSavedValue<bool>(
            "menu_glow_enabled",
            true
        );
    }

    if (glowOn) {
        Mod::get()->setSavedValue("menu_rgb_ui", false);
    } else if (
        Mod::get()->getSavedValue<bool>("menu_rgb_ui", false)
    ) {
        this->addChild(
            RGBEffect::createTree(
                60.f,
                0.8f,
                0.85f,
                10.f,
                true
            )
        );
    }

    return true;
}

void WbTabMenuLayer::applyMenuChrome() {
    auto* mod = Mod::get();

    auto bg = settingColor(
        "background_color",
        ccc3(25, 28, 40)
    );

    int opacity = 255;

    try {
        opacity = static_cast<int>(
            mod->getSettingValue<int64_t>(
                "menu_background_opacity"
            )
        );
    } catch (...) {
        opacity = static_cast<int>(
            mod->getSavedValue<int64_t>(
                "menu_background_opacity",
                255
            )
        );
    }

    if (m_bgSprite) {
        m_bgSprite->setColor(bg);
        m_bgSprite->setOpacity(
            static_cast<GLubyte>(
                std::clamp(opacity, 40, 255)
            )
        );
    }
}

void WbTabMenuLayer::spawnGlowSlides() {
    if (!m_glowLayer) {
        return;
    }

    m_glowLayer->removeAllChildren();

    m_slideA = nullptr;
    m_slideB = nullptr;

    bool enabled = true;

    try {
        enabled = Mod::get()->getSettingValue<bool>(
            "menu_glow_enabled"
        );
    } catch (...) {
        enabled = Mod::get()->getSavedValue<bool>(
            "menu_glow_enabled",
            true
        );
    }

    if (Mod::get()->hasSavedValue("menu_glow_enabled_ui")) {
        enabled = Mod::get()->getSavedValue<bool>(
            "menu_glow_enabled_ui",
            enabled
        );
    }

    if (!enabled) {
        return;
    }

    if (Mod::get()->getSavedValue<bool>("menu_rgb_ui", false)) {
        Mod::get()->setSavedValue("menu_rgb_ui", false);

        if (auto* kids = this->getChildren()) {
            for (int i = kids->count() - 1; i >= 0; --i) {
                if (auto* fx = typeinfo_cast<RGBEffect*>(
                    kids->objectAtIndex(i)
                )) {
                    fx->removeFromParentAndCleanup(true);
                }
            }
        }
    }

    auto blue = settingColor(
        "menu_glow_color_blue",
        ccc3(0, 30, 150)
    );

    auto violet = settingColor(
        "menu_glow_color_violet",
        ccc3(80, 0, 155)
    );

    int opacity = 200;

    try {
        opacity = static_cast<int>(
            Mod::get()->getSettingValue<int64_t>(
                "menu_glow_opacity"
            )
        );
    } catch (...) {
        opacity = static_cast<int>(
            Mod::get()->getSavedValue<int64_t>(
                "menu_glow_opacity",
                255
            )
        );
    }

    opacity = std::clamp(opacity, 0, 255);

    CCRect bounds{
        18.f,
        18.f,
        m_size.width - 120.f,
        m_size.height - 36.f
    };

    m_slideA = WbGlowSlide::create(
        blue,
        CCSize{110.f, 78.f},
        48.f,
        2.8f
    );

    m_slideB = WbGlowSlide::create(
        violet,
        CCSize{140.f, 96.f},
        36.f,
        3.6f
    );

    if (m_slideA) {
        m_slideA->setBounds(bounds);
        m_slideA->setPeakOpacity(
            static_cast<GLubyte>(opacity)
        );

        m_slideA->setPosition({
            bounds.origin.x + 70.f,
            bounds.origin.y + 90.f
        });

        m_glowLayer->addChild(m_slideA);
    }

    if (m_slideB) {
        m_slideB->setBounds(bounds);
        m_slideB->setPeakOpacity(
            static_cast<GLubyte>(opacity)
        );

        m_slideB->setPosition({
            bounds.origin.x + 200.f,
            bounds.origin.y + 150.f
        });

        m_glowLayer->addChild(m_slideB);
    }
}

void WbTabMenuLayer::onClose(CCObject* sender) {
    auto& g = Global::get();
    if (g.layer == this)
        g.layer = nullptr;
    geode::Popup::onClose(sender);
}

void WbTabMenuLayer::buildSideTabs() {
    m_tabMenu = CCMenu::create();

    if (!m_tabMenu) {
        return;
    }

    m_tabMenu->setPosition({0, 0});
    m_mainLayer->addChild(m_tabMenu, 5);

    float const y = m_size.height - 46.f;

    m_tabButtons.clear();

    for (int i = 0; i < static_cast<int>(WbTab::Count); ++i) {
        auto* sprite = makeTabLabel(
            kTabNames[i],
            i == 0
        );

        if (!sprite) {
            continue;
        }

        auto* button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(WbTabMenuLayer::onTabBtn)
        );

        if (!button) {
            continue;
        }

        button->setTag(i);
        button->setPosition({55.f + i * 90.f, y});

        m_tabMenu->addChild(button);
        m_tabButtons.push_back(button);
    }
}

void WbTabMenuLayer::onTabBtn(CCObject* sender) {
    auto* node = static_cast<CCNode*>(sender);

    if (!node) {
        return;
    }

    selectTab(
        static_cast<WbTab>(node->getTag())
    );
}

void WbTabMenuLayer::selectTab(WbTab tab) {
    if (tab < WbTab::Record || tab >= WbTab::Count) {
        return;
    }

    m_tab = tab;

    for (auto* button : m_tabButtons) {
        if (!button) {
            continue;
        }

        int index = button->getTag();

        if (index < 0 || index >= static_cast<int>(WbTab::Count)) {
            continue;
        }

        auto* sprite = makeTabLabel(
            kTabNames[index],
            index == static_cast<int>(tab)
        );

        if (sprite) {
            button->setSprite(sprite);
        }
    }

    if (auto* status = static_cast<CCLabelBMFont*>(m_mainLayer->getChildByID("wb-status"))) {
        auto& g = Global::get();
        char const* state = g.state == state::recording ? "Recording"
            : g.state == state::playing ? "Playing" : "Idle";
        status->setString(fmt::format("{}  |  {} inputs  |  {:.0f} TPS",
            state, g.macro.inputs.size(), g.macro.framerate).c_str());
        status->limitLabelWidth(420.f, 0.35f, 0.1f);
    }

    clearContent();

    switch (tab) {
        case WbTab::Record:
            buildRecordTab();
            break;

        case WbTab::Settings:
            buildSettingsTab();
            break;

        case WbTab::Render:
            buildRenderTab();
            break;

        case WbTab::RenderSettings:
            buildRenderSettingsTab();
            break;

        case WbTab::Index:
            buildIndexTab();
            break;

        case WbTab::Animation:
            buildAnimationTab();
            break;

        default:
            break;
    }

    darkenLabels(m_content);
}

void WbTabMenuLayer::clearContent() {
    if (m_content) {
        m_content->removeAllChildren();
    }

    if (!m_content) {
        return;
    }

    m_contentMenu = CCMenu::create();

    if (!m_contentMenu) {
        return;
    }

    m_contentMenu->setPosition(m_size / 2);
    m_content->addChild(m_contentMenu);
}

void WbTabMenuLayer::addToggleGrid(
    CCMenu* menu,
    std::vector<WbToggleRow> const& rows,
    float startY,
    float colGap,
    float rowGap
) {
    if (!menu || !m_content) {
        return;
    }

    // Long lists scroll; short grids stay below the buttons
    bool const scrolls = rows.size() > 8;
    float const leftX = -180.f;
    colGap = 190.f;

    CCNode* labelParent = m_content;
    CCPoint labelOrigin = m_size / 2;

    if (scrolls) {
        float const viewW = 390.f, viewH = 236.f;
        rowGap = 31.f;
        float const innerH = std::max(viewH, ((rows.size() + 1) / 2) * rowGap);

        auto* scroll = ScrollLayer::create({viewW, viewH});
        scroll->setAnchorPoint({0.f, 0.f});
        scroll->setPosition({m_size.width / 2 - 200.f, m_size.height / 2 - 118.f});
        scroll->m_contentLayer->setContentSize({viewW, innerH});
        m_content->addChild(scroll);

        auto* inner = CCMenu::create();
        inner->setPosition({200.f, innerH});
        scroll->m_contentLayer->addChild(inner);
        menu = inner;

        labelParent = scroll->m_contentLayer;
        labelOrigin = ccp(200.f, innerH);
        startY = -rowGap / 2;
        scroll->moveToTop();
    }

    float const toggleScale = std::min(0.68f, (rowGap - 1.f) / 33.f);

    for (size_t i = 0; i < rows.size(); ++i) {
        auto const& row = rows[i];

        int col = static_cast<int>(i % 2);
        int r = static_cast<int>(i / 2);

        float x = leftX + col * colGap;
        float y = startY - r * rowGap;

        bool on = false;

        if (!row.saveKey.empty()) {
            on = Mod::get()->getSavedValue<bool>(
                row.saveKey,
                false
            );
        }

        auto* toggle = makeToggle(
            this,
            menu_selector(WbTabMenuLayer::onToggle),
            on,
            row.saveKey.c_str()
        );

        if (toggle) {
            toggle->setScale(toggleScale);
            toggle->setPosition({x, y});
            menu->addChild(toggle);
        }

        auto* label = CCLabelBMFont::create(
            row.label.c_str(),
            "bigFont.fnt"
        );

        if (label) {
            label->limitLabelWidth(130.f, 0.4f, 0.1f);
            label->setAnchorPoint({0.f, 0.5f});

            label->setPosition(
                labelOrigin + ccp(x + 16.f, y)
            );

            labelParent->addChild(label);
        }

        if (row.hasPlus && row.plusId != PlusNone) {
            auto* plusSprite =
                CCSprite::createWithSpriteFrameName(
                    "GJ_plusBtn_001.png"
                );

            if (!plusSprite) {
                plusSprite =
                    CCSprite::createWithSpriteFrameName(
                        "GJ_editBtn_001.png"
                    );
            }

            if (plusSprite) {
                plusSprite->setScale(0.32f);

                auto* plus = CCMenuItemSpriteExtra::create(
                    plusSprite,
                    this,
                    menu_selector(WbTabMenuLayer::onPlus)
                );

                if (plus) {
                    plus->setTag(row.plusId);
                    plus->setPosition({
                        x + 166.f,
                        y
                    });

                    menu->addChild(plus);
                }
            }
        }
    }
}

void WbTabMenuLayer::onToggle(CCObject* sender) {
    auto* toggle = static_cast<CCMenuItemToggler*>(sender);

    if (!toggle) {
        return;
    }

    std::string id = toggle->getID();

    if (id.empty()) {
        return;
    }

    bool value = !toggle->isToggled();

    Mod::get()->setSavedValue(id, value);

    auto& g = Global::get();

    if (id == "macro_speedhack_enabled") {
        g.speedhackEnabled = value;
    }

    if (id == "macro_tps_enabled") {
        g.tpsEnabled = value;
    }

    if (id == "macro_frame_stepper") {
        g.frameStepper = value;

        if (value) {
            Global::frameStepperOn();
        } else {
            Global::frameStepperOff();
        }
    }

    if (id == "macro_show_trajectory") {
        g.showTrajectory = value;
    }

    if (id == "p2_input_mirror") {
        g.p2mirror = value;
    }

    if (id == "clickbot_enabled") {
        g.clickbotEnabled = value;
    }

    if (id == "macro_layout_mode") {
        g.layoutMode = value;
    }

    if (id == "macro_hitboxes") {
        FeatureManager::get().setEnabled("hitboxes", value);
    }

    if (id == "macro_seed_enabled") {
        g.seedEnabled = value;
    }

    if (
        id == "menu_glow_enabled" ||
        id == "menu_glow_enabled_ui"
    ) {
        Mod::get()->setSavedValue("menu_glow_enabled", value);
        Mod::get()->setSavedValue("menu_glow_enabled_ui", value);

        if (value) {
            Mod::get()->setSavedValue("menu_rgb_ui", false);

            if (auto* kids = this->getChildren()) {
                for (int i = kids->count() - 1; i >= 0; --i) {
                    if (auto* fx = typeinfo_cast<RGBEffect*>(
                        kids->objectAtIndex(i)
                    )) {
                        fx->removeFromParentAndCleanup(true);
                    }
                }
            }
        }

        spawnGlowSlides();
    }

    if (id == "menu_rgb_ui" && value) {
        Mod::get()->setSavedValue("menu_glow_enabled", false);
        Mod::get()->setSavedValue("menu_glow_enabled_ui", false);

        spawnGlowSlides();

        if (auto* kids = this->getChildren()) {
            bool has = false;

            for (int i = 0; i < kids->count(); ++i) {
                if (typeinfo_cast<RGBEffect*>(kids->objectAtIndex(i))) {
                    has = true;
                    break;
                }
            }

            if (!has) {
                this->addChild(
                    RGBEffect::createTree(
                        60.f,
                        0.8f,
                        0.85f,
                        10.f,
                        true
                    )
                );
            }
        }
    }

    // Render UI mirrors
    if (id == "ui_zero_copy") {
        try {
            Mod::get()->setSettingValue(
                "homeless_zero_copy",
                value
            );
        } catch (...) {}
    }

    if (id == "ui_pbo") {
        try {
            Mod::get()->setSettingValue(
                "homeless_pbo",
                value
            );
        } catch (...) {}
    }

    if (id == "ui_mt_render") {
        try {
            Mod::get()->setSettingValue(
                "homeless_multithreading",
                value
            );
        } catch (...) {}
    }
}

void WbTabMenuLayer::onPlus(CCObject* sender) {
    auto* node = static_cast<CCNode*>(sender);

    if (!node) {
        return;
    }

    int id = node->getTag();

    switch (id) {
        case PlusNoclip:
            NoclipSettingsLayer::create()->show();
            break;

        case PlusTrajectory:
            TrajectorySettingsLayer::create()->show();
            break;

        case PlusClickbot:
            ClickbotLayer::create()->show();
            break;

        case PlusAutoclicker:
            AutoclickerLayer::create()->show();
            break;

        case PlusFakeTaps:
            FakeTapsSettingsLayer::create()->show();
            break;

        case PlusMirror:
            MirrorSettingsLayer::create()->show();
            break;

        case PlusAutosave:
            AutoSaveLayer::create()->show();
            break;

        case PlusPathfinder:
            PathFinderSettingsLayer::create()->show();
            break;

        case PlusSwift:
            SwiftClickSettingsLayer::create()->show();
            break;

        case PlusAutoSwift:
            AutoSwiftClickSettingsLayer::create()->show();
            break;

        case PlusRenderSettings:
            if (auto* layer = RenderSettingsLayer::create()) {
                layer->show();
            }
            break;

        case PlusGeode:
            geode::openSettingsPopup(Mod::get());
            break;

        case PlusFeatures:
            if (auto* layer = FeatureListLayer::create()) {
                layer->show();
            }
            break;

        default:
            break;
    }
}

// -------------------- Record tab --------------------

void WbTabMenuLayer::buildRecordTab() {
    auto& g = Global::get();

    auto* title = CCLabelBMFont::create(
        "RECORD",
        "goldFont.fnt"
    );

    if (title) {
        title->setScale(0.42f);
        title->setPosition(m_size / 2 + ccp(-10.f, 128.f));
        m_content->addChild(title);
    }

    auto addButton = [&](
        char const* text,
        char const* frame,
        SEL_MenuHandler selector,
        CCPoint position
    ) {
        auto* sprite = ButtonSprite::create(
            text,
            "bigFont.fnt",
            frame,
            0.55f
        );

        if (!sprite) {
            return;
        }

        sprite->setScale(0.62f);

        auto* button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            selector
        );

        if (!button) {
            return;
        }

        button->setPosition(position);
        m_contentMenu->addChild(button);
    };

    addButton(
        g.state == state::recording ? "Stop Rec" : "Record",
        "GJ_button_01.png",
        menu_selector(WbTabMenuLayer::onRecord),
        {-55.f, 72.f}
    );

    addButton(
        g.state == state::playing ? "Stop" : "Play",
        "GJ_button_02.png",
        menu_selector(WbTabMenuLayer::onPlay),
        {35.f, 72.f}
    );

    addButton(
        "Save",
        "GJ_button_04.png",
        menu_selector(WbTabMenuLayer::onSave),
        {-55.f, 38.f}
    );

    addButton(
        "Load",
        "GJ_button_04.png",
        menu_selector(WbTabMenuLayer::onLoad),
        {35.f, 38.f}
    );

    addButton(
        "Editor",
        "GJ_button_05.png",
        menu_selector(WbTabMenuLayer::onEditor),
        {-55.f, 4.f}
    );

    addButton(
        "Timeline",
        "GJ_button_05.png",
        menu_selector(WbTabMenuLayer::onTimeline),
        {35.f, 4.f}
    );

    addButton(
        "Features",
        "GJ_button_03.png",
        menu_selector(WbTabMenuLayer::onFeatures),
        {-55.f, -30.f}
    );

    addButton(
        "Classic UI",
        "GJ_button_03.png",
        menu_selector(WbTabMenuLayer::onOpenClassic),
        {35.f, -30.f}
    );

    std::vector<WbToggleRow> rows = {
        {"Ignore Inputs", "macro_ignore_inputs"},
        {"Frame Stepper", "macro_frame_stepper"},
        {"Show Frame", "macro_show_frame_label"},
        {"Auto Save", "macro_auto_save", true, PlusAutosave},
        {"Safe Mode", "macro_auto_safe_mode"},
        {"Seed Lock", "macro_seed_enabled"},
        {"Path Finder", "macro_pathfinder_enabled", true, PlusPathfinder},
        {"Ghost Play", "macro_show_ghost"},
    };

    addToggleGrid(
        m_contentMenu,
        rows,
        -72.f,
        158.f,
        22.f
    );

}

// -------------------- Settings tab --------------------

void WbTabMenuLayer::buildSettingsTab() {
    auto* title = CCLabelBMFont::create(
        "SETTINGS",
        "goldFont.fnt"
    );

    if (title) {
        title->setScale(0.4f);
        title->setPosition(m_size / 2 + ccp(-10.f, 128.f));
        m_content->addChild(title);
    }

    std::vector<WbToggleRow> rows = {
        {"Noclip", "macro_noclip", true, PlusNoclip},
        {"Show Trajectory", "macro_show_trajectory", true, PlusTrajectory},
        {"Show Hitboxes", "macro_hitboxes"},
        {"Hitboxes On Death", "macro_hitboxes_on_death"},
        {"Coin Finder", "macro_coin_finder"},
        {"Layout Mode", "macro_layout_mode"},
        {"Clickbot", "clickbot_enabled", true, PlusClickbot},
        {"Autoclicker", "autoclicker_enabled", true, PlusAutoclicker},
        {"Fake Taps", "faketaps", true, PlusFakeTaps},
        {"Input Mirror", "p2_input_mirror", true, PlusMirror},
        {"Swift Click", "swift_click_enabled", true, PlusSwift},
        {"Auto Swift Click", "auto_swift_click_enabled", true, PlusAutoSwift},
        {"Speedhack", "macro_speedhack_enabled"},
        {"TPS Bypass", "macro_tps_enabled"},
        {"No Mirror Portal", "no_mirror_portal"},
        {"Instant Mirror", "instant_mirror_portal"},
        {"Disable Shaders", "disable_shaders"},
        {"Practice Music", "macro_practice_music"},
        {"Hide Attempts", "macro_hide_attempts"},
        {"Hide Progress", "macro_hide_progress"},
        {"Confirm Exit", "macro_confirm_on_exit"},
        {"Force Cursor", "menu_show_cursor"},
        {"Pause On Open", "menu_pause_on_open"},
        {"Show Pause Btn", "menu_show_button"},
        {"Classic Menu", "classic_menu"},
        {"RGB Menu UI", "menu_rgb_ui"},
    };

    addToggleGrid(
        m_contentMenu,
        rows,
        112.f,
        160.f,
        20.f
    );

    auto* more = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "All Geode Settings",
            "bigFont.fnt",
            "GJ_button_04.png",
            0.4f
        ),
        this,
        menu_selector(WbTabMenuLayer::onGeodeSettings)
    );

    if (more) {
        more->setPosition({-10.f, -145.f});
        more->setScale(0.85f);
        m_contentMenu->addChild(more);
    }
}

// -------------------- Render tab --------------------

void WbTabMenuLayer::buildRenderTab() {
    auto* title = CCLabelBMFont::create(
        "RENDER",
        "goldFont.fnt"
    );

    if (title) {
        title->setScale(0.42f);
        title->setPosition(m_size / 2 + ccp(-10.f, 128.f));
        m_content->addChild(title);
    }

    auto& g = Global::get();

    auto* go = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            g.renderer.recording ? "Stop Render" : "Start Render",
            "bigFont.fnt",
            "GJ_button_01.png",
            0.5f
        ),
        this,
        menu_selector(WbTabMenuLayer::onToggleRender)
    );

    if (go) {
        go->setPosition({-10.f, 95.f});
        m_contentMenu->addChild(go);
    }

    auto* presets = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "Presets",
            "bigFont.fnt",
            "GJ_button_02.png",
            0.45f
        ),
        this,
        menu_selector(WbTabMenuLayer::onPresets)
    );

    if (presets) {
        presets->setPosition({-130.f, 55.f});
        m_contentMenu->addChild(presets);
    }

    auto* check = CCMenuItemExt::createSpriteExtra(
        ButtonSprite::create("Check GPU / FFmpeg", "bigFont.fnt", "GJ_button_05.png", 0.5f),
        [](auto) { wb::showGpuCheck(); });
    check->setScale(0.7f);
    check->setPosition({-115.f, -95.f});
    m_contentMenu->addChild(check);

    // Render queue: queue the loaded macro, then render them all
    auto* queueAdd = CCMenuItemExt::createSpriteExtra(
        ButtonSprite::create("+ Queue", "bigFont.fnt", "GJ_button_05.png", 0.5f),
        [](auto) { wb::queue::add(); });
    queueAdd->setScale(0.7f);
    queueAdd->setPosition({5.f, -95.f});
    m_contentMenu->addChild(queueAdd);

    auto* queueRun = CCMenuItemExt::createSpriteExtra(
        ButtonSprite::create("Run Queue", "bigFont.fnt", "GJ_button_01.png", 0.5f),
        [this](auto) {
            if (!wb::queue::running && !wb::queue::items.empty() && PlayLayer::get()) {
                queueInMainThread([self = Ref(this)] {
                    self->onClose(nullptr);
                    wb::queue::run();
                });
                return;
            }
            wb::queue::run();
        });
    queueRun->setScale(0.7f);
    queueRun->setPosition({95.f, -95.f});
    m_contentMenu->addChild(queueRun);

    // YouTube quick presets
    char const* quickNames[] = {"1080p60", "1440p60", "4K60"};
    for (int i = 0; i < 3; ++i) {
        auto* quick = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(quickNames[i], "bigFont.fnt", "GJ_button_05.png", 0.4f),
            this,
            menu_selector(WbTabMenuLayer::onQuickPreset)
        );
        quick->setTag(i);
        quick->setScale(0.75f);
        quick->setPosition({-50.f + i * 75.f, 55.f});
        m_contentMenu->addChild(quick);
    }

    auto* mod = Mod::get();

    try {
        mod->setSavedValue(
            "ui_zero_copy",
            mod->getSettingValue<bool>("homeless_zero_copy")
        );

        mod->setSavedValue(
            "ui_pbo",
            mod->getSettingValue<bool>("homeless_pbo")
        );

        mod->setSavedValue(
            "ui_mt_render",
            mod->getSettingValue<bool>("homeless_multithreading")
        );
    } catch (...) {}

    std::vector<WbToggleRow> rows = {
        {"Hide Labels", "render_hide_labels"},
        {"Only Song", "render_only_song"},
        {"Record Audio", "render_record_audio"},
        {"Include Endscreen", "render_endscreen"},
        {"Zero-Copy (UI)", "ui_zero_copy"},
        {"PBO Capture (UI)", "ui_pbo"},
        {"MT Queue (UI)", "ui_mt_render"},
    };

    // No NVENC: hide the Zero-Copy switch
    if (!wb::zeroCopySupported()) {
        rows.erase(rows.begin() + 4);
    }

    addToggleGrid(
        m_contentMenu,
        rows,
        5.f,
        160.f,
        22.f
    );

    auto* note = CCLabelBMFont::create(
        wb::zeroCopySupported()
            ? "Zero-Copy/PBO also in Geode settings (homeless_*)"
            : "Zero-Copy is off: this GPU has no NVENC",
        "chatFont.fnt"
    );

    if (note) {
        note->setScale(0.32f);
        note->setPosition(m_size / 2 + ccp(-10.f, -122.f));
        m_content->addChild(note);
    }
}

// -------------------- Render settings tab --------------------

void WbTabMenuLayer::buildRenderSettingsTab() {
    auto* title = CCLabelBMFont::create(
        "RENDER SETTINGS",
        "goldFont.fnt"
    );

    if (title) {
        title->setScale(0.38f);
        title->setPosition(m_size / 2 + ccp(-10.f, 128.f));
        m_content->addChild(title);
    }

    auto* open = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "Open Full Panel",
            "bigFont.fnt",
            "GJ_button_02.png",
            0.45f
        ),
        this,
        menu_selector(WbTabMenuLayer::onOpenRenderSettings)
    );

    if (open) {
        open->setPosition({-10.f, 65.f});
        m_contentMenu->addChild(open);
    }

    auto* mod = Mod::get();

    auto infoString = fmt::format(
        "{}x{} @ {} fps\nCodec: {}",
        mod->getSavedValue<std::string>("render_width2", "1920"),
        mod->getSavedValue<std::string>("render_height", "1080"),
        mod->getSavedValue<std::string>("render_fps", "60"),
        mod->getSavedValue<std::string>("render_codec", "h264_nvenc")
    );

    auto* info = CCLabelBMFont::create(
        infoString.c_str(),
        "chatFont.fnt"
    );

    if (info) {
        info->setScale(0.42f);
        info->setAlignment(kCCTextAlignmentCenter);
        info->setPosition(m_size / 2 + ccp(-10.f, -15.f));
        m_content->addChild(info);
    }
}

// -------------------- Index tab --------------------

void WbTabMenuLayer::buildIndexTab() {
    auto* title = CCLabelBMFont::create(
        "MACRO INDEX",
        "goldFont.fnt"
    );

    if (title) {
        title->setScale(0.42f);
        title->setPosition(m_size / 2 + ccp(-10.f, 128.f));
        m_content->addChild(title);
    }

    auto* open = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "Macro Index",
            "bigFont.fnt",
            "GJ_button_01.png",
            0.5f
        ),
        this,
        menu_selector(WbTabMenuLayer::onOpenIndex)
    );

    if (open) {
        open->setPosition({-10.f, 55.f});
        m_contentMenu->addChild(open);
    }

    auto* save = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "Save Macro",
            "bigFont.fnt",
            "GJ_button_04.png",
            0.5f
        ),
        this,
        menu_selector(WbTabMenuLayer::onSave)
    );

    if (save) {
        save->setPosition({-10.f, 15.f});
        m_contentMenu->addChild(save);
    }

    auto* note = CCLabelBMFont::create(
        "Browse the online macro index.\nIndex URL is in Geode settings.",
        "chatFont.fnt"
    );

    if (note) {
        note->setScale(0.35f);
        note->setAlignment(kCCTextAlignmentCenter);
        note->setPosition(m_size / 2 + ccp(-10.f, -65.f));
        m_content->addChild(note);
    }
}

// -------------------- Animation tab --------------------

void WbTabMenuLayer::buildAnimationTab() {
    auto* title = CCLabelBMFont::create(
        "ANIMATION",
        "goldFont.fnt"
    );

    if (title) {
        title->setScale(0.42f);
        title->setPosition(m_size / 2 + ccp(-10.f, 128.f));
        m_content->addChild(title);
    }

    auto* note = CCLabelBMFont::create(
        "Two glow slides drift inside the menu.\n"
        "Colors / opacity from Geode settings:\n"
        "menu_glow_*, background_color",
        "chatFont.fnt"
    );

    if (note) {
        note->setScale(0.35f);
        note->setAlignment(kCCTextAlignmentCenter);
        note->setPosition(m_size / 2 + ccp(-10.f, 75.f));
        m_content->addChild(note);
    }

    std::vector<WbToggleRow> rows = {
        {"Glow Enabled", "menu_glow_enabled_ui"},
        {"RGB Menu Tint", "menu_rgb_ui"},
        {"Enable Blur", "menu_enable_blur"},
    };

    if (!Mod::get()->hasSavedValue("menu_glow_enabled_ui")) {
        bool glowEnabled = true;

        try {
            glowEnabled = Mod::get()->getSettingValue<bool>(
                "menu_glow_enabled"
            );
        } catch (...) {}

        Mod::get()->setSavedValue(
            "menu_glow_enabled_ui",
            glowEnabled
        );
    }

    addToggleGrid(
        m_contentMenu,
        rows,
        10.f,
        160.f,
        26.f
    );

    auto* reload = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "Reload Glow",
            "bigFont.fnt",
            "GJ_button_02.png",
            0.45f
        ),
        this,
        menu_selector(WbTabMenuLayer::onReloadGlow)
    );

    if (reload) {
        reload->setPosition({-10.f, -55.f});
        m_contentMenu->addChild(reload);
    }

    auto* openGeode = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(
            "Edit Colors (Geode)",
            "bigFont.fnt",
            "GJ_button_04.png",
            0.4f
        ),
        this,
        menu_selector(WbTabMenuLayer::onGeodeSettings)
    );

    if (openGeode) {
        openGeode->setPosition({-10.f, -95.f});
        m_contentMenu->addChild(openGeode);
    }

    spawnGlowSlides();
}

// -------------------- Actions --------------------

void WbTabMenuLayer::onRecord(CCObject*) {
    auto& g = Global::get();

    if (Global::hasIncompatibleMods()) {
        selectTab(WbTab::Record);
        return;
    }

    if (g.state == state::playing) {
        g.state = state::none;
    }

    bool wasRecording = (g.state == state::recording);

    g.state = wasRecording
        ? state::none
        : state::recording;

    if (g.state == state::recording) {
        g.currentAction = 0;
        g.currentFrameFix = 0;
        g.restart = true;
        g.lastAutoSaveMS = std::chrono::steady_clock::now();

        if (auto* playLayer = PlayLayer::get()) {
            if (!playLayer->m_isPaused) {
                playLayer->pauseGame(false);
            }
        }
    } else if (wasRecording) {
        float fps =
            g.macro.framerate > 1.f
                ? g.macro.framerate
                : 240.f;

        int last = g.macro.inputs.empty()
            ? g.macro.lastRecordedFrame
            : g.macro.inputs.back().frame;

        double seconds =
            static_cast<double>(last) /
            static_cast<double>(fps);

        if (seconds >= 4.0 * 60.0) {
            Notification::create(
                "Long macro (4m+): prefer Hydro when saving",
                NotificationIcon::Info
            )->show();
        }
    }

    Interface::updateLabels();
    Interface::updateButtons();
    Macro::updateTPS();

    selectTab(WbTab::Record);
}

void WbTabMenuLayer::onPlay(CCObject*) {
    auto& g = Global::get();

    if (Global::hasIncompatibleMods()) {
        selectTab(WbTab::Record);
        return;
    }

    if (g.state == state::recording) {
        g.state = state::none;
    }

    g.state = (g.state == state::playing)
        ? state::none
        : state::playing;

    if (g.state == state::playing) {
        g.currentAction = 0;
        g.currentFrameFix = 0;
        g.macro.DllBotMacro = true;
    } else {
        g.macro.DllBotMacro = false;
    }

    Interface::updateLabels();
    Interface::updateButtons();
    Macro::updateTPS();

    selectTab(WbTab::Record);
}

void WbTabMenuLayer::onSave(CCObject*) {
    SaveMacroLayer::open();
}

void WbTabMenuLayer::onLoad(CCObject*) {
    LoadMacroLayer::open(this, this, false);
}

void WbTabMenuLayer::onEditor(CCObject*) {
    MacroEditLayer::open(false);
}

void WbTabMenuLayer::onFeatures(CCObject*) {
    if (auto* layer = FeatureListLayer::create()) {
        layer->show();
    }
}

void WbTabMenuLayer::onOpenIndex(CCObject*) {
    MacroIndexPopup::open();
}

void WbTabMenuLayer::onQuickPreset(CCObject* sender) {
    struct Preset { char const* width; char const* height; char const* bitrate; };
    constexpr Preset presets[] = {
        {"1920", "1080", "12"}, {"2560", "1440", "24"}, {"3840", "2160", "50"}
    };
    auto const& p = presets[static_cast<CCNode*>(sender)->getTag()];

    auto* mod = Mod::get();
    mod->setSavedValue<std::string>("render_width2", p.width);
    mod->setSavedValue<std::string>("render_height", p.height);
    mod->setSavedValue<std::string>("render_bitrate", p.bitrate);
    mod->setSavedValue<std::string>("render_fps", "60");

    Notification::create(
        fmt::format("Render: {}x{} 60fps {}M", p.width, p.height, p.bitrate),
        NotificationIcon::Success
    )->show();
}

void WbTabMenuLayer::onReloadGlow(CCObject*) {
    spawnGlowSlides();
}

void WbTabMenuLayer::onOpenRenderSettings(CCObject*) {
    if (auto* layer = RenderSettingsLayer::create()) {
        layer->show();
    }
}

void WbTabMenuLayer::onToggleRender(CCObject*) {
    Renderer::toggle();
    selectTab(WbTab::Render);
}

void WbTabMenuLayer::onGeodeSettings(CCObject*) {
    geode::openSettingsPopup(Mod::get());
}

void WbTabMenuLayer::onOpenClassic(CCObject*) {
    Mod::get()->setSavedValue("classic_menu", true);

    onClose(nullptr);
    RecordLayer::openMenu(true);
}

void WbTabMenuLayer::onTimeline(CCObject*) {
    MacroTimelineLayer::open();
}

void WbTabMenuLayer::onPresets(CCObject*) {
    if (auto* layer = RenderPresetsLayer::create()) {
        layer->show();
    }
}