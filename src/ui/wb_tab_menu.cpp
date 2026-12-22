#include "wb_tab_menu.hpp"
#include "record_layer.hpp"
#include "game_ui.hpp"
#include "load_macro_layer.hpp"
#include "save_macro_layer.hpp"
#include "render_settings_layer.hpp"
#include "render_presets_layer.hpp"
#include "FeatureListLayer.hpp"
#include "macro_editor.hpp"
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
#include <cmath>
#include <cstdlib>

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
CCNode* makeTabLabel(char const* text, bool active) {
    auto* bg = CCScale9Sprite::create("square02b_001.png");
    bg->setContentSize({92.f, 24.f});
    bg->setColor(active ? ccc3(45, 130, 210) : ccc3(32, 34, 48));
    bg->setOpacity(active ? 240 : 170);
    auto* lbl = CCLabelBMFont::create(text, "bigFont.fnt");
    lbl->setScale(0.26f);
    lbl->setPosition(bg->getContentSize() / 2);
    bg->addChild(lbl);
    return bg;
}

CCMenuItemToggler* makeToggle(CCObject* target, SEL_MenuHandler sel, bool on, char const* id) {
    auto* off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
    auto* onSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
    off->setScale(0.5f);
    onSpr->setScale(0.5f);
    auto* t = CCMenuItemToggler::create(off, onSpr, target, sel);
    t->setID(id);
    t->toggle(on);
    return t;
}

ccColor3B settingColor(char const* key, ccColor3B fallback) {
    // Geode color setting returns ccColor3B via getSettingValue
    try {
        return Mod::get()->getSettingValue<ccColor3B>(key);
    } catch (...) {
        return fallback;
    }
}
} // namespace

// -------------------- NineSlice glow slides --------------------
WbGlowSlide* WbGlowSlide::create(ccColor3B color, CCSize size, float speed, float fadePeriod) {
    auto* n = new WbGlowSlide();
    if (n && n->init(color, size, speed, fadePeriod)) {
        n->autorelease();
        return n;
    }
    CC_SAFE_DELETE(n);
    return nullptr;
}

bool WbGlowSlide::init(ccColor3B color, CCSize size, float speed, float fadePeriod) {
    if (!CCNode::init()) return false;
    m_baseSize = size;
    m_size = size;
    m_fadePeriod = std::max(0.4f, fadePeriod);
    m_fadeT = static_cast<float>(std::rand() % 1000) / 1000.f;
    m_morphT = static_cast<float>(std::rand() % 1000) / 1000.f;
    // Slightly different morph speed per slide so they don't sync
    m_morphPeriod = 2.4f + static_cast<float>(std::rand() % 180) / 100.f; // 2.4..4.2s
    m_morphAmount = 0.22f + static_cast<float>(std::rand() % 16) / 100.f; // 0.22..0.38

    m_slice = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
    if (!m_slice)
        m_slice = CCScale9Sprite::create("GJ_square02.png");
    if (m_slice) {
        m_slice->setContentSize(size);
        m_slice->setColor(color);
        m_slice->setOpacity(m_peakOpacity);
        m_slice->setAnchorPoint({0.5f, 0.5f});
        m_slice->setBlendFunc({GL_SRC_ALPHA, GL_ONE});
        addChild(m_slice);
    }

    float ang = static_cast<float>(std::rand() % 360) * 3.14159265f / 180.f;
    m_vel = ccp(std::cos(ang) * speed, std::sin(ang) * speed);
    scheduleUpdate();
    return true;
}

void WbGlowSlide::update(float dt) {
    constexpr float kTau = 6.2831853f;

    // --- continuous opacity fade ---
    m_fadeT += dt / m_fadePeriod;
    if (m_fadeT > 1.f) m_fadeT -= std::floor(m_fadeT);
    float wave = 0.5f + 0.5f * std::sin(m_fadeT * kTau);
    float alpha = 0.15f + 0.85f * wave;

    // --- continuous size morph (NineSlice contentSize) ---
    // Width and height use out-of-phase sines so the panel "breathes" unevenly.
    m_morphT += dt / m_morphPeriod;
    if (m_morphT > 1.f) m_morphT -= std::floor(m_morphT);
    float mx = std::sin(m_morphT * kTau);
    float my = std::sin(m_morphT * kTau + 1.7f); // phase offset
    float sx = 1.f + m_morphAmount * mx;
    float sy = 1.f + m_morphAmount * my * 0.85f;
    m_size = CCSize{m_baseSize.width * sx, m_baseSize.height * sy};

    if (m_slice) {
        m_slice->setContentSize(m_size);
        m_slice->setOpacity(static_cast<GLubyte>(m_peakOpacity * alpha));
        // optional soft skew via scaleX/Y on node for extra deformation feel
        setScaleX(1.f + 0.04f * my);
        setScaleY(1.f + 0.04f * mx);
    }

    // --- free movement (use current morphed half-size for bounds) ---
    auto p = getPosition();
    p.x += m_vel.x * dt;
    p.y += m_vel.y * dt;

    float halfW = m_size.width * 0.5f * getScaleX();
    float halfH = m_size.height * 0.5f * getScaleY();
    float minX = m_bounds.origin.x + halfW;
    float maxX = m_bounds.origin.x + m_bounds.size.width - halfW;
    float minY = m_bounds.origin.y + halfH;
    float maxY = m_bounds.origin.y + m_bounds.size.height - halfH;

    if (p.x < minX) { p.x = minX; m_vel.x = std::fabs(m_vel.x); }
    if (p.x > maxX) { p.x = maxX; m_vel.x = -std::fabs(m_vel.x); }
    if (p.y < minY) { p.y = minY; m_vel.y = std::fabs(m_vel.y); }
    if (p.y > maxY) { p.y = maxY; m_vel.y = -std::fabs(m_vel.y); }

    m_vel.x += std::sin(p.y * 0.015f) * 12.f * dt;
    m_vel.y += std::cos(p.x * 0.015f) * 12.f * dt;
    float sp = std::sqrt(m_vel.x * m_vel.x + m_vel.y * m_vel.y);
    float maxSp = 100.f;
    if (sp > maxSp) {
        m_vel.x = m_vel.x / sp * maxSp;
        m_vel.y = m_vel.y / sp * maxSp;
    }
    setPosition(p);
}

// -------------------- Menu layer --------------------
WbTabMenuLayer* WbTabMenuLayer::create() {
    auto* ret = new WbTabMenuLayer();
    if (ret && ret->initAnchored(440.f, 280.f, "GJ_square02.png")) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

void WbTabMenuLayer::openMenu(CCObject*) {
    if (auto* layer = create())
        layer->show();
}

bool WbTabMenuLayer::setup() {
    setTitle("White Bot");
    if (m_closeBtn) m_closeBtn->setScale(0.65f);

    applyMenuChrome();

    // Glow layer under content (NineSlice slides)
    // Clip glow slides so they stay under the panel (not over right tabs)
    m_glowLayer = CCNode::create();
    m_glowLayer->setID("wb-glow-layer");
    // Mask plate: dark rect matching content area (left of tabs)
    auto* mask = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
    if (mask) {
        mask->setContentSize({m_size.width - 100.f, m_size.height - 24.f});
        mask->setPosition({(m_size.width - 100.f) * 0.5f + 8.f, m_size.height * 0.5f});
        mask->setOpacity(1); // almost invisible stencil source
        mask->setID("wb-glow-mask");
    }
    if (auto* clip = CCClippingNode::create()) {
        if (mask) clip->setStencil(mask);
        clip->setAlphaThreshold(0.05f);
        clip->addChild(m_glowLayer);
        clip->setID("wb-glow-clip");
        m_mainLayer->addChild(clip, -1);
    } else {
        m_mainLayer->addChild(m_glowLayer, -1);
    }
    spawnGlowSlides();

    m_content = CCNode::create();
    m_content->setContentSize(m_mainLayer->getContentSize());
    m_mainLayer->addChild(m_content, 1);

    buildSideTabs();
    selectTab(WbTab::Record);

    // RGB UI only when glow animation is OFF
    bool glowOn = true;
    try { glowOn = Mod::get()->getSettingValue<bool>("menu_glow_enabled"); }
    catch (...) { glowOn = Mod::get()->getSavedValue<bool>("menu_glow_enabled", true); }
    if (glowOn) {
        Mod::get()->setSavedValue("menu_rgb_ui", false);
    } else if (Mod::get()->getSavedValue<bool>("menu_rgb_ui", false)) {
        this->addChild(RGBEffect::createTree(60.f, 0.8f, 0.85f, 10.f, true));
    }
    return true;
}

void WbTabMenuLayer::applyMenuChrome() {
    auto* mod = Mod::get();
    auto bg = settingColor("background_color", ccc3(25, 28, 40));
    int opacity = 255;
    try {
        opacity = mod->getSettingValue<int64_t>("menu_background_opacity");
    } catch (...) {
        opacity = mod->getSavedValue<int64_t>("menu_background_opacity", 255);
    }
    if (m_bgSprite) {
        m_bgSprite->setColor(bg);
        m_bgSprite->setOpacity(static_cast<GLubyte>(std::clamp(opacity, 40, 255)));
    }
}

void WbTabMenuLayer::spawnGlowSlides() {
    if (!m_glowLayer) return;
    m_glowLayer->removeAllChildren();
    m_slideA = m_slideB = nullptr;

    bool enabled = true;
    try {
        enabled = Mod::get()->getSettingValue<bool>("menu_glow_enabled");
    } catch (...) {
        enabled = Mod::get()->getSavedValue<bool>("menu_glow_enabled", true);
    }
    // also respect UI toggle
    if (Mod::get()->hasSavedValue("menu_glow_enabled_ui"))
        enabled = Mod::get()->getSavedValue<bool>("menu_glow_enabled_ui", enabled);

    if (!enabled) return;

    // Animation glow ON → force RGB UI off (mutual exclusion)
    if (Mod::get()->getSavedValue<bool>("menu_rgb_ui", false)) {
        Mod::get()->setSavedValue("menu_rgb_ui", false);
        // strip any existing RGB effect on this popup
        if (auto* kids = this->getChildren()) {
            for (int i = kids->count() - 1; i >= 0; --i) {
                if (auto* fx = typeinfo_cast<RGBEffect*>(kids->objectAtIndex(i)))
                    fx->removeFromParentAndCleanup(true);
            }
        }
    }

    auto blue = settingColor("menu_glow_color_blue", ccc3(0, 30, 150));
    auto violet = settingColor("menu_glow_color_violet", ccc3(80, 0, 155));
    int op = 200;
    try {
        op = static_cast<int>(Mod::get()->getSettingValue<int64_t>("menu_glow_opacity"));
    } catch (...) {
        op = static_cast<int>(Mod::get()->getSavedValue<int64_t>("menu_glow_opacity", 255));
    }
    op = std::clamp(op, 0, 255);

    // Stay inside menu, leave room for right-side tabs
    CCRect bounds{18.f, 18.f, m_size.width - 120.f, m_size.height - 36.f};

    m_slideA = WbGlowSlide::create(blue, CCSize{110.f, 78.f}, 48.f, 2.8f);
    m_slideB = WbGlowSlide::create(violet, CCSize{140.f, 96.f}, 36.f, 3.6f);
    if (m_slideA) {
        m_slideA->setBounds(bounds);
        m_slideA->setPeakOpacity(static_cast<GLubyte>(op));
        m_slideA->setPosition({bounds.origin.x + 70.f, bounds.origin.y + 90.f});
        m_glowLayer->addChild(m_slideA);
    }
    if (m_slideB) {
        m_slideB->setBounds(bounds);
        m_slideB->setPeakOpacity(static_cast<GLubyte>(op));
        m_slideB->setPosition({bounds.origin.x + 200.f, bounds.origin.y + 150.f});
        m_glowLayer->addChild(m_slideB);
    }
}

void WbTabMenuLayer::onClose(CCObject* s) {
    Popup::onClose(s);
}

void WbTabMenuLayer::buildSideTabs() {
    m_tabMenu = CCMenu::create();
    m_tabMenu->setPosition({0, 0});
    m_mainLayer->addChild(m_tabMenu, 5);

    char const* names[] = {
        "Record", "Settings", "Render", "Render Set.", "Index", "Animation"
    };
    float const rightX = m_size.width / 2 - 50.f;
    float y = m_size.height / 2 - 48.f;
    m_tabButtons.clear();
    for (int i = 0; i < static_cast<int>(WbTab::Count); ++i) {
        auto* spr = makeTabLabel(names[i], i == 0);
        auto* btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(WbTabMenuLayer::onTabBtn));
        btn->setTag(i);
        btn->setPosition({rightX, y});
        m_tabMenu->addChild(btn);
        m_tabButtons.push_back(btn);
        y -= 30.f;
    }
}

void WbTabMenuLayer::onTabBtn(CCObject* sender) {
    selectTab(static_cast<WbTab>(static_cast<CCNode*>(sender)->getTag()));
}

void WbTabMenuLayer::selectTab(WbTab tab) {
    m_tab = tab;
    char const* names[] = {
        "Record", "Settings", "Render", "Render Set.", "Index", "Animation"
    };
    for (int i = 0; i < static_cast<int>(m_tabButtons.size()); ++i) {
        m_tabButtons[i]->setSprite(makeTabLabel(names[i], i == static_cast<int>(tab)));
    }
    clearContent();
    switch (tab) {
        case WbTab::Record: buildRecordTab(); break;
        case WbTab::Settings: buildSettingsTab(); break;
        case WbTab::Render: buildRenderTab(); break;
        case WbTab::RenderSettings: buildRenderSettingsTab(); break;
        case WbTab::Index: buildIndexTab(); break;
        case WbTab::Animation: buildAnimationTab(); break;
        default: break;
    }
}

void WbTabMenuLayer::clearContent() {
    if (m_content) m_content->removeAllChildren();
    m_contentMenu = CCMenu::create();
    m_contentMenu->setPosition(m_size / 2);
    m_content->addChild(m_contentMenu);
}

void WbTabMenuLayer::addToggleGrid(
    CCMenu* menu, std::vector<WbToggleRow> const& rows,
    float startY, float colGap, float rowGap
) {
    float const leftX = -150.f;
    for (size_t i = 0; i < rows.size(); ++i) {
        auto const& row = rows[i];
        int col = static_cast<int>(i % 2);
        int r = static_cast<int>(i / 2);
        float x = leftX + col * colGap;
        float y = startY - r * rowGap;

        bool on = false;
        if (!row.saveKey.empty())
            on = Mod::get()->getSavedValue<bool>(row.saveKey, false);

        auto* toggle = makeToggle(this, menu_selector(WbTabMenuLayer::onToggle), on,
                                  row.saveKey.c_str());
        toggle->setPosition({x, y});
        menu->addChild(toggle);

        auto* lbl = CCLabelBMFont::create(row.label.c_str(), "bigFont.fnt");
        lbl->setScale(0.26f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition(m_size / 2 + ccp(x + 12.f, y));
        m_content->addChild(lbl);

        if (row.hasPlus && row.plusId != PlusNone) {
            auto* plusSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
            if (!plusSpr) plusSpr = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
            if (plusSpr) {
                plusSpr->setScale(0.32f);
                auto* plus = CCMenuItemSpriteExtra::create(
                    plusSpr, this, menu_selector(WbTabMenuLayer::onPlus));
                plus->setTag(row.plusId);
                plus->setPosition({x + colGap - 38.f, y});
                menu->addChild(plus);
            }
        }
    }
}

void WbTabMenuLayer::onToggle(CCObject* sender) {
    auto* t = static_cast<CCMenuItemToggler*>(sender);
    std::string id = t->getID();
    if (id.empty()) return;
    bool value = !t->isToggled();
    Mod::get()->setSavedValue(id, value);

    auto& g = Global::get();
    if (id == "macro_speedhack_enabled") g.speedhackEnabled = value;
    if (id == "macro_tps_enabled") g.tpsEnabled = value;
    if (id == "macro_frame_stepper") {
        g.frameStepper = value;
        if (value) Global::frameStepperOn(); else Global::frameStepperOff();
    }
    if (id == "macro_show_trajectory") g.showTrajectory = value;
    if (id == "p2_input_mirror") g.p2mirror = value;
    if (id == "clickbot_enabled") g.clickbotEnabled = value;
    if (id == "macro_layout_mode") g.layoutMode = value;
    if (id == "macro_hitboxes") FeatureManager::get().setEnabled("hitboxes", value);
    if (id == "macro_seed_enabled") g.seedEnabled = value;
    if (id == "menu_glow_enabled" || id == "menu_glow_enabled_ui") {
        Mod::get()->setSavedValue("menu_glow_enabled", value);
        Mod::get()->setSavedValue("menu_glow_enabled_ui", value);
        if (value) {
            // Animation menu ON → RGB UI forced OFF
            Mod::get()->setSavedValue("menu_rgb_ui", false);
            if (auto* kids = this->getChildren()) {
                for (int i = kids->count() - 1; i >= 0; --i) {
                    if (auto* fx = typeinfo_cast<RGBEffect*>(kids->objectAtIndex(i)))
                        fx->removeFromParentAndCleanup(true);
                }
            }
        }
        spawnGlowSlides();
    }
    if (id == "menu_rgb_ui" && value) {
        // RGB ON → animation glow forced OFF
        Mod::get()->setSavedValue("menu_glow_enabled", false);
        Mod::get()->setSavedValue("menu_glow_enabled_ui", false);
        spawnGlowSlides();
        if (auto* kids = this->getChildren()) {
            bool has = false;
            for (int i = 0; i < kids->count(); ++i) {
                if (typeinfo_cast<RGBEffect*>(kids->objectAtIndex(i))) { has = true; break; }
            }
            if (!has)
                this->addChild(RGBEffect::createTree(60.f, 0.8f, 0.85f, 10.f, true));
        }
    }
}

    // Render UI mirrors → attempt to push into Mod settings when possible
    if (id == "ui_zero_copy") {
        try { Mod::get()->setSettingValue("homeless_zero_copy", value); } catch (...) {}
    }
    if (id == "ui_pbo") {
        try { Mod::get()->setSettingValue("homeless_pbo", value); } catch (...) {}
    }
    if (id == "ui_mt_render") {
        try { Mod::get()->setSettingValue("homeless_multithreading", value); } catch (...) {}
    }

void WbTabMenuLayer::onPlus(CCObject* sender) {
    int id = static_cast<CCNode*>(sender)->getTag();
    switch (id) {
        case PlusNoclip: NoclipSettingsLayer::create()->show(); break;
        case PlusTrajectory: TrajectorySettingsLayer::create()->show(); break;
        case PlusClickbot: ClickbotLayer::create()->show(); break;
        case PlusAutoclicker: AutoclickerSettingsLayer::create()->show(); break;
        case PlusFakeTaps: FakeTapsSettingsLayer::create()->show(); break;
        case PlusMirror: MirrorSettingsLayer::create()->show(); break;
        case PlusAutosave: AutosaveSettingsLayer::create()->show(); break;
        case PlusPathfinder: PathFinderSettingsLayer::create()->show(); break;
        case PlusSwift: SwiftClickSettingsLayer::create()->show(); break;
        case PlusAutoSwift: AutoSwiftClickSettingsLayer::create()->show(); break;
        case PlusRenderSettings:
            if (auto* l = RenderSettingsLayer::create()) l->show();
            break;
        case PlusGeode: geode::openSettingsPopup(Mod::get()); break;
        case PlusFeatures:
            if (auto* l = FeatureListLayer::create()) l->show();
            break;
        default: break;
    }
}

void WbTabMenuLayer::buildRecordTab() {
    auto& g = Global::get();
    auto* title = CCLabelBMFont::create("RECORD", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition(m_size / 2 + ccp(-50.f, 112.f));
    m_content->addChild(title);

    char const* status = "Idle";
    if (g.state == state::recording) status = "Recording";
    else if (g.state == state::playing) status = "Playing";
    auto* st = CCLabelBMFont::create(status, "chatFont.fnt");
    st->setScale(0.5f);
    st->setPosition(m_size / 2 + ccp(-50.f, 96.f));
    m_content->addChild(st);

    auto addBtn = [&](char const* text, char const* frame, SEL_MenuHandler sel, CCPoint pos) {
        auto* spr = ButtonSprite::create(text, "bigFont.fnt", frame, 0.55f);
        spr->setScale(0.62f);
        auto* b = CCMenuItemSpriteExtra::create(spr, this, sel);
        b->setPosition(pos);
        m_contentMenu->addChild(b);
    };
    addBtn(g.state == state::recording ? "Stop Rec" : "Record", "GJ_button_01.png",
           menu_selector(WbTabMenuLayer::onRecord), {-105.f, 58.f});
    addBtn(g.state == state::playing ? "Stop" : "Play", "GJ_button_02.png",
           menu_selector(WbTabMenuLayer::onPlay), {-15.f, 58.f});
    addBtn("Save", "GJ_button_04.png", menu_selector(WbTabMenuLayer::onSave), {-105.f, 24.f});
    addBtn("Load", "GJ_button_04.png", menu_selector(WbTabMenuLayer::onLoad), {-15.f, 24.f});
    addBtn("Editor", "GJ_button_05.png", menu_selector(WbTabMenuLayer::onEditor), {-105.f, -10.f});
    addBtn("Timeline", "GJ_button_05.png", menu_selector(WbTabMenuLayer::onTimeline), {-15.f, -10.f});
    addBtn("Features", "GJ_button_03.png", menu_selector(WbTabMenuLayer::onFeatures), {-105.f, -44.f});
    addBtn("Classic UI", "GJ_button_03.png", menu_selector(WbTabMenuLayer::onOpenClassic), {-15.f, -44.f});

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
    addToggleGrid(m_contentMenu, rows, -72.f, 158.f, 22.f);

    auto* info = CCLabelBMFont::create(
        fmt::format("Inputs: {} | {:.0f} FPS", g.macro.inputs.size(), g.macro.framerate).c_str(),
        "chatFont.fnt");
    info->setScale(0.38f);
    info->setPosition(m_size / 2 + ccp(-50.f, -125.f));
    m_content->addChild(info);
}

void WbTabMenuLayer::buildSettingsTab() {
    auto* title = CCLabelBMFont::create("SETTINGS", "goldFont.fnt");
    title->setScale(0.4f);
    title->setPosition(m_size / 2 + ccp(-50.f, 112.f));
    m_content->addChild(title);

    // Full settings matrix (matches classic pages + new features)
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
    addToggleGrid(m_contentMenu, rows, 92.f, 162.f, 20.f);

    auto* more = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("All Geode Settings", "bigFont.fnt", "GJ_button_04.png", 0.4f),
        this, menu_selector(WbTabMenuLayer::onGeodeSettings));
    more->setPosition({-50.f, -128.f});
    more->setScale(0.85f);
    m_contentMenu->addChild(more);
}

void WbTabMenuLayer::buildRenderTab() {
    auto* title = CCLabelBMFont::create("RENDER", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition(m_size / 2 + ccp(-50.f, 112.f));
    m_content->addChild(title);

    auto& g = Global::get();
    auto* go = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(g.renderer.recording ? "Stop Render" : "Start Render",
                             "bigFont.fnt", "GJ_button_01.png", 0.5f),
        this, menu_selector(WbTabMenuLayer::onToggleRender));
    go->setPosition({-50.f, 70.f});
    m_contentMenu->addChild(go);

    auto* presets = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Presets", "bigFont.fnt", "GJ_button_02.png", 0.45f),
        this, menu_selector(WbTabMenuLayer::onPresets));
    presets->setPosition({-50.f, 35.f});
    m_contentMenu->addChild(presets);

    // Mirror Geode settings into saved values once so toggles work
    auto* mod = Mod::get();
    try {
        mod->setSavedValue("ui_zero_copy", mod->getSettingValue<bool>("homeless_zero_copy"));
        mod->setSavedValue("ui_pbo", mod->getSettingValue<bool>("homeless_pbo"));
        mod->setSavedValue("ui_mt_render", mod->getSettingValue<bool>("homeless_multithreading"));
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
    addToggleGrid(m_contentMenu, rows, 5.f, 160.f, 22.f);

    auto* note = CCLabelBMFont::create(
        "Zero-Copy/PBO also in Geode settings (homeless_*)",
        "chatFont.fnt");
    note->setScale(0.32f);
    note->setPosition(m_size / 2 + ccp(-50.f, -90.f));
    m_content->addChild(note);
}

void WbTabMenuLayer::buildRenderSettingsTab() {
    auto* title = CCLabelBMFont::create("RENDER SETTINGS", "goldFont.fnt");
    title->setScale(0.38f);
    title->setPosition(m_size / 2 + ccp(-50.f, 112.f));
    m_content->addChild(title);

    auto* open = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Open Full Panel", "bigFont.fnt", "GJ_button_02.png", 0.45f),
        this, menu_selector(WbTabMenuLayer::onOpenRenderSettings));
    open->setPosition({-50.f, 50.f});
    m_contentMenu->addChild(open);

    auto* mod = Mod::get();
    auto infoStr = fmt::format(
        "{}x{} @ {} fps\nCodec: {}",
        mod->getSavedValue<std::string>("render_width2", "1920"),
        mod->getSavedValue<std::string>("render_height", "1080"),
        mod->getSavedValue<std::string>("render_fps", "60"),
        mod->getSavedValue<std::string>("render_codec", "h264_nvenc"));
    auto* info = CCLabelBMFont::create(infoStr.c_str(), "chatFont.fnt");
    info->setScale(0.42f);
    info->setAlignment(kCCTextAlignmentCenter);
    info->setPosition(m_size / 2 + ccp(-50.f, -10.f));
    m_content->addChild(info);
}

void WbTabMenuLayer::buildIndexTab() {
    auto* title = CCLabelBMFont::create("MACRO INDEX", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition(m_size / 2 + ccp(-50.f, 112.f));
    m_content->addChild(title);

    auto* open = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Load / Browse", "bigFont.fnt", "GJ_button_01.png", 0.5f),
        this, menu_selector(WbTabMenuLayer::onLoad));
    open->setPosition({-50.f, 40.f});
    m_contentMenu->addChild(open);

    auto* save = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Save Macro", "bigFont.fnt", "GJ_button_04.png", 0.5f),
        this, menu_selector(WbTabMenuLayer::onSave));
    save->setPosition({-50.f, 0.f});
    m_contentMenu->addChild(save);

    auto* note = CCLabelBMFont::create(
        "Opens local macro folder browser.\nIndex URL is in Geode settings.",
        "chatFont.fnt");
    note->setScale(0.35f);
    note->setAlignment(kCCTextAlignmentCenter);
    note->setPosition(m_size / 2 + ccp(-50.f, -50.f));
    m_content->addChild(note);
}

void WbTabMenuLayer::buildAnimationTab() {
    auto* title = CCLabelBMFont::create("ANIMATION", "goldFont.fnt");
    title->setScale(0.42f);
    title->setPosition(m_size / 2 + ccp(-50.f, 112.f));
    m_content->addChild(title);

    auto* note = CCLabelBMFont::create(
        "Two glow slides drift inside the menu.\nColors / opacity from Geode settings:\n"
        "menu_glow_*, background_color",
        "chatFont.fnt");
    note->setScale(0.35f);
    note->setAlignment(kCCTextAlignmentCenter);
    note->setPosition(m_size / 2 + ccp(-50.f, 55.f));
    m_content->addChild(note);

    // Local toggles that also affect glow (saved values mirrored)
    std::vector<WbToggleRow> rows = {
        {"Glow Enabled", "menu_glow_enabled_ui"},
        {"RGB Menu Tint", "menu_rgb_ui"},
        {"Enable Blur", "menu_enable_blur"},
    };
    // seed glow enabled from setting
    if (!Mod::get()->hasSavedValue("menu_glow_enabled_ui")) {
        bool ge = true;
        try { ge = Mod::get()->getSettingValue<bool>("menu_glow_enabled"); } catch (...) {}
        Mod::get()->setSavedValue("menu_glow_enabled_ui", ge);
    }
    addToggleGrid(m_contentMenu, rows, 10.f, 160.f, 26.f);

    auto* reload = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Reload Glow", "bigFont.fnt", "GJ_button_02.png", 0.45f),
        this, menu_selector(WbTabMenuLayer::onGeodeSettings));
    // Use a dedicated reload - reuse spawn via toggle path
    reload->setPosition({-50.f, -50.f});
    m_contentMenu->addChild(reload);

    auto* openGeode = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Edit Colors (Geode)", "bigFont.fnt", "GJ_button_04.png", 0.4f),
        this, menu_selector(WbTabMenuLayer::onGeodeSettings));
    openGeode->setPosition({-50.f, -85.f});
    m_contentMenu->addChild(openGeode);

    // Force respawn slides when visiting tab
    spawnGlowSlides();
}

void WbTabMenuLayer::onRecord(CCObject*) {
    auto& g = Global::get();
    if (Global::hasIncompatibleMods()) {
        selectTab(WbTab::Record);
        return;
    }
    if (g.state == state::playing)
        g.state = state::none;

    bool wasRecording = (g.state == state::recording);
    g.state = wasRecording ? state::none : state::recording;

    if (g.state == state::recording) {
        g.currentAction = 0;
        g.currentFrameFix = 0;
        g.restart = true;
        g.lastAutoSaveMS = std::chrono::steady_clock::now();
        if (auto* pl = PlayLayer::get()) {
            if (!pl->m_isPaused)
                pl->pauseGame(false);
        }
    } else if (wasRecording) {
        // Stopped recording — recommend Hydro for long macros (4+ minutes)
        float fps = g.macro.framerate > 1.f ? g.macro.framerate : 240.f;
        int last = g.macro.inputs.empty() ? g.macro.lastRecordedFrame
                                         : g.macro.inputs.back().frame;
        double sec = static_cast<double>(last) / static_cast<double>(fps);
        if (sec >= 4.0 * 60.0) {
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
    if (g.state == state::recording)
        g.state = state::none;

    g.state = (g.state == state::playing) ? state::none : state::playing;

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

void WbTabMenuLayer::onSave(CCObject*) { SaveMacroLayer::open(); }
void WbTabMenuLayer::onLoad(CCObject*) { LoadMacroLayer::open(this, this, false); }
void WbTabMenuLayer::onEditor(CCObject*) { MacroEditLayer::open(false); }
void WbTabMenuLayer::onFeatures(CCObject*) {
    if (auto* l = FeatureListLayer::create()) l->show();
}
void WbTabMenuLayer::onOpenIndex(CCObject*) { onLoad(nullptr); }
void WbTabMenuLayer::onOpenRenderSettings(CCObject*) {
    if (auto* l = RenderSettingsLayer::create()) l->show();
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
    if (auto* l = RenderPresetsLayer::create())
        l->show();
}
