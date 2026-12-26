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
constexpr char const* kSeasonalLogoId = "wb-seasonal-logo";
constexpr char const* kCycleButtonId = "wb-logo-cycle";

struct LogoEntry {
    char const* file;
    int startMMDD;
    int endMMDD;
    int priority;
};

static constexpr LogoEntry kLogos[] = {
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
    std::time_t now = std::time(nullptr);
    std::tm localTime{};

#ifdef _WIN32
    if (localtime_s(&localTime, &now) != 0)
        return 101;
#else
    if (!localtime_r(&now, &localTime))
        return 101;
#endif

    return (localTime.tm_mon + 1) * 100 + localTime.tm_mday;
}

bool inWindow(int day, int start, int end) {
    if (start <= end)
        return day >= start && day <= end;

    // Handles seasonal ranges crossing December -> January.
    return day >= start || day <= end;
}

LogoEntry const* pickAutoLogo() {
    int day = todayMMDD();
    LogoEntry const* best = nullptr;

    for (auto const& entry : kLogos) {
        if (!inWindow(day, entry.startMMDD, entry.endMMDD))
            continue;

        if (!best || entry.priority > best->priority)
            best = &entry;
    }

    // Winter is the fallback when no seasonal range matches.
    return best ? best : &kLogos[kLogoCount - 1];
}

LogoEntry const* pickByIndex(int index) {
    if (index < 0)
        return pickAutoLogo();

    index %= static_cast<int>(kLogoCount);
    return &kLogos[static_cast<size_t>(index)];
}

CCSprite* loadLogoSprite(char const* file) {
    if (!file || !*file)
        return nullptr;

    // Geode packs resources/logos/<file> into the resource bundle.
    std::string spritePath = std::string("logos/") + file;

    auto* sprite = CCSprite::create(spritePath.c_str());

    if (!sprite)
        sprite = CCSprite::createWithSpriteFrameName(spritePath.c_str());

    if (!sprite) {
        auto path = Mod::get()->getResourcesDir() / "logos" / file;
        sprite = CCSprite::create(path.string().c_str());
    }

    return sprite;
}

void applySpriteToPlay(CCNode* playButton, CCSprite* logo) {
    if (!playButton || !logo)
        return;

    // Remove the previous seasonal logo.
    if (auto* oldLogo = playButton->getChildByID(kSeasonalLogoId))
        oldLogo->removeFromParent();

    // Keep the original Play button children hidden only after
    // a replacement logo has been loaded successfully.
    for (auto* child : CCArrayExt<CCNode*>(playButton->getChildren())) {
        if (!child || child->getID() == kSeasonalLogoId)
            continue;

        child->setVisible(false);
    }

    logo->setID(kSeasonalLogoId);
    logo->setAnchorPoint({0.5f, 0.5f});

    auto contentSize = playButton->getContentSize();

    if (contentSize.width < 1.f || contentSize.height < 1.f)
        contentSize = CCSize{100.f, 100.f};

    logo->setPosition({
        contentSize.width * 0.5f,
        contentSize.height * 0.5f
    });

    float targetWidth = contentSize.width * 0.92f;
    auto logoSize = logo->getContentSize();

    if (logoSize.width > 1.f && targetWidth > 1.f)
        logo->setScale(targetWidth / logoSize.width);

    playButton->addChild(logo, 10);
}

void applyLogo(MenuLayer* layer, char const* file) {
    if (!layer || !file)
        return;

    auto* playButton = layer->getChildByIDRecursive(kPlayBtnId);

    if (!playButton)
        return;

    auto* sprite = loadLogoSprite(file);

    if (!sprite) {
        log::warn("Seasonal logo missing in resources: {}", file);
        return;
    }

    applySpriteToPlay(playButton, sprite);
}

} // namespace

class $modify(WbSeasonalLogoMenu, MenuLayer) {
    struct Fields {
        CCMenuItemSpriteExtra* cycleBtn = nullptr;
    };

    bool init() {
        if (!MenuLayer::init())
            return false;

        bool logoEnabled =
            Mod::get()->getSavedValue<bool>(kSaveEnabled, true);

        try {
            if (Mod::get()->hasSetting("seasonal_logo")) {
                logoEnabled =
                    Mod::get()->getSettingValue<bool>("seasonal_logo")
                    && logoEnabled;
            }
        } catch (...) {
            // Keep the saved value if the setting cannot be read.
        }

        if (!logoEnabled)
            return true;

        this->scheduleOnce(
            schedule_selector(WbSeasonalLogoMenu::deferredApply),
            0.f
        );

        return true;
    }

    void deferredApply(float) {
        int index = Mod::get()->getSavedValue<int>(kSaveIndex, -1);

        auto const* entry = pickByIndex(index);

        if (!entry)
            return;

        applyLogo(this, entry->file);
        ensureCycleButton();
    }

    void ensureCycleButton() {
        if (m_fields->cycleBtn)
            return;

        auto* playButton = this->getChildByIDRecursive(kPlayBtnId);

        if (!playButton)
            return;

        // Avoid creating duplicate buttons.
        if (this->getChildByIDRecursive(kCycleButtonId))
            return;

        auto* sprite =
            CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");

        if (!sprite)
            return;

        sprite->setScale(0.35f);
        sprite->setFlipX(true);

        auto* button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(WbSeasonalLogoMenu::onCycleLogo)
        );

        if (!button)
            return;

        button->setID(kCycleButtonId);

        auto* parentMenu =
            typeinfo_cast<CCMenu*>(playButton->getParent());

        if (!parentMenu)
            return;

        auto position = playButton->getPosition();

        button->setPosition({
            position.x + 55.f,
            position.y - 40.f
        });

        parentMenu->addChild(button);
        m_fields->cycleBtn = button;
    }

    void onCycleLogo(CCObject*) {
        int index = Mod::get()->getSavedValue<int>(kSaveIndex, -1);

        if (index < 0) {
            index = 0;
        } else {
            ++index;
        }

        if (index >= static_cast<int>(kLogoCount)) {
            Mod::get()->setSavedValue(kSaveIndex, -1);

            auto const* entry = pickAutoLogo();

            Notification::create(
                fmt::format("Logo: auto ({})", entry->file),
                NotificationIcon::Success
            )->show();

            applyLogo(this, entry->file);
            return;
        }

        Mod::get()->setSavedValue(kSaveIndex, index);

        auto const* entry =
            &kLogos[static_cast<size_t>(index)];

        Notification::create(
            fmt::format("Logo: {}", entry->file),
            NotificationIcon::Success
        )->show();

        applyLogo(this, entry->file);
    }
};