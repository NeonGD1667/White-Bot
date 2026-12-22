// Seasonal Play-button logos from resources/logos/ (compressed ~256px).
// Geode mod-list icon: root logo.png (also compressed).

#include "../includes.hpp"

#include <Geode/modify/MenuLayer.hpp>
#include <ctime>
#include <string>

using namespace geode::prelude;

namespace {

constexpr char const* kSaveIndex = "wb_logo_index";
constexpr char const* kSaveEnabled = "wb_logo_enabled";
constexpr char const* kPlayBtnId = "play-button";

struct LogoEntry {
    char const* file; // under resources/logos/
    int startMMDD;
    int endMMDD;
    int priority;
};

static LogoEntry const kLogos[] = {
    {"white-bot-logo-epiphany.png", 101, 110, 50},
    {"white-bot-logo-tet.png", 115, 220, 80},
    {"white-bot-logo-valentine.png", 207, 214, 90},
    {"white-bot-logo-womens-day.png", 301, 308, 90},
    {"white-bot-logo-lent.png", 215, 415, 40},
    {"white-bot-logo-palm-sunday.png", 320, 420, 45},
    {"white-bot-logo-easter.png", 320, 425, 70},
    {"white-bot-logo-cherry-blossom.png", 315, 430, 35},
    {"white-bot-logo-mothers-day.png", 501, 515, 85},
    {"white-bot-logo-vesak.png", 501, 531, 50},
    {"white-bot-logo-fathers-day.png", 601, 625, 85},
    {"white-bot-logo-tanabata.png", 701, 710, 80},
    {"white-bot-logo-vu-lan.png", 801, 825, 75},
    {"white-bot-logo-assumption.png", 810, 820, 70},
    {"white-bot-logo-back-to-school.png", 825, 920, 60},
    {"white-bot-logo-teachers-day.png", 1115, 1125, 80},
    {"white-bot-logo-national-day.png", 828, 905, 90},
    {"white-bot-logo-trung-thu.png", 905, 1010, 75},
    {"white-bot-logo-halloween.png", 1020, 1101, 90},
    {"white-bot-logo-all-saints.png", 1101, 1102, 70},
    {"white-bot-logo-all-souls.png", 1102, 1103, 70},
    {"white-bot-logo-advent.png", 1201, 1224, 60},
    {"white-bot-logo-christmas.png", 1220, 1231, 95},
    {"white-bot-logo-hoi-an-lantern.png", 110, 220, 30},
    {"white-bot-logo-rainy-day.png", 501, 1031, 15},
    {"white-bot-logo-pentecost.png", 501, 630, 25},
    {"white-bot-logo-spring.png", 301, 531, 10},
    {"white-bot-logo-summer.png", 601, 831, 10},
    {"logo_autumn.png", 901, 1130, 10},
    {"white-bot-logo-winter-v2.png", 1201, 229, 10},
};

constexpr size_t kLogoCount = sizeof(kLogos) / sizeof(kLogos[0]);

int todayMMDD() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return (tm.tm_mon + 1) * 100 + tm.tm_mday;
}

bool inWindow(int day, int start, int end) {
    if (start <= end)
        return day >= start && day <= end;
    return day >= start || day <= end;
}

LogoEntry const* pickAutoLogo() {
    int day = todayMMDD();
    LogoEntry const* best = nullptr;
    for (size_t i = 0; i < kLogoCount; ++i) {
        auto const& e = kLogos[i];
        if (!inWindow(day, e.startMMDD, e.endMMDD))
            continue;
        if (!best || e.priority > best->priority)
            best = &e;
    }
    return best ? best : &kLogos[kLogoCount - 1];
}

LogoEntry const* pickByIndex(int idx) {
    if (idx < 0)
        return pickAutoLogo();
    idx %= static_cast<int>(kLogoCount);
    if (idx < 0)
        idx += static_cast<int>(kLogoCount);
    return &kLogos[static_cast<size_t>(idx)];
}

CCSprite* loadLogoSprite(char const* file) {
    // Geode packs resources/logos/<file> → spritesheet path "logos/<file>"_spr
    std::string sprPath = std::string("logos/") + file;
    auto* spr = CCSprite::create(sprPath.c_str());
    if (!spr)
        spr = CCSprite::createWithSpriteFrameName(sprPath.c_str());
    if (!spr) {
        // absolute path into unpacked resources
        auto p = Mod::get()->getResourcesDir() / "logos" / file;
        spr = CCSprite::create(p.string().c_str());
    }
    return spr;
}

void applySpriteToPlay(CCNode* playBtn, CCSprite* logo) {
    if (!playBtn || !logo)
        return;
    for (auto* ch : CCArrayExt<CCNode*>(playBtn->getChildren())) {
        if (ch->getID() == "wb-seasonal-logo"_spr)
            continue;
        ch->setVisible(false);
    }
    if (auto* old = playBtn->getChildByID("wb-seasonal-logo"_spr))
        old->removeFromParent();

    logo->setID("wb-seasonal-logo"_spr);
    logo->setAnchorPoint({0.5f, 0.5f});
    auto cs = playBtn->getContentSize();
    if (cs.width < 1.f)
        cs = {100.f, 100.f};
    logo->setPosition({cs.width * 0.5f, cs.height * 0.5f});
    float targetW = cs.width * 0.92f;
    auto sz = logo->getContentSize();
    if (sz.width > 1.f && targetW > 1.f)
        logo->setScale(targetW / sz.width);
    playBtn->addChild(logo, 10);
}

void applyLogo(MenuLayer* layer, char const* file) {
    auto* play = layer->getChildByIDRecursive(kPlayBtnId);
    if (!play)
        return;
    auto* spr = loadLogoSprite(file);
    if (!spr) {
        log::warn("Seasonal logo missing in resources: {}", file);
        return;
    }
    applySpriteToPlay(play, spr);
}

} // namespace

class $modify(WbSeasonalLogoMenu, MenuLayer) {
    struct Fields {
        CCMenuItemSpriteExtra* cycleBtn = nullptr;
    };

    bool init() {
        if (!MenuLayer::init())
            return false;
        bool logoOn = Mod::get()->getSavedValue<bool>(kSaveEnabled, true);
        try {
            if (Mod::get()->hasSetting("seasonal_logo"))
                logoOn = Mod::get()->getSettingValue<bool>("seasonal_logo") && logoOn;
        } catch (...) {}
        if (!logoOn)
            return true;
        this->scheduleOnce(schedule_selector(WbSeasonalLogoMenu::deferredApply), 0.f);
        return true;
    }

    void deferredApply(float) {
        int idx = Mod::get()->getSavedValue<int>(kSaveIndex, -1);
        applyLogo(this, pickByIndex(idx)->file);
        ensureCycleButton();
    }

    void ensureCycleButton() {
        if (m_fields->cycleBtn)
            return;
        auto* play = this->getChildByIDRecursive(kPlayBtnId);
        if (!play)
            return;
        auto* spr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        if (!spr)
            return;
        spr->setScale(0.35f);
        spr->setFlipX(true);
        auto* btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(WbSeasonalLogoMenu::onCycleLogo)
        );
        btn->setID("wb-logo-cycle"_spr);
        if (auto* parentMenu = typeinfo_cast<CCMenu*>(play->getParent())) {
            auto p = play->getPosition();
            btn->setPosition({p.x + 55.f, p.y - 40.f});
            parentMenu->addChild(btn);
            m_fields->cycleBtn = btn;
        }
    }

    void onCycleLogo(CCObject*) {
        int idx = Mod::get()->getSavedValue<int>(kSaveIndex, -1);
        if (idx < 0)
            idx = 0;
        else {
            idx += 1;
            if (idx >= static_cast<int>(kLogoCount)) {
                Mod::get()->setSavedValue(kSaveIndex, -1);
                auto const* e = pickAutoLogo();
                Notification::create(
                    fmt::format("Logo: auto ({})", e->file),
                    NotificationIcon::Success
                )->show();
                applyLogo(this, e->file);
                return;
            }
        }
        Mod::get()->setSavedValue(kSaveIndex, idx);
        auto const* e = &kLogos[static_cast<size_t>(idx)];
        Notification::create(fmt::format("Logo: {}", e->file), NotificationIcon::Success)
            ->show();
        applyLogo(this, e->file);
    }
};
