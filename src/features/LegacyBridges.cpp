#include "Feature.hpp"
#include "FeatureManager.hpp"
#include "../includes.hpp"

// Bridges FeatureManager toggles ↔ Global / saved values (gradual migration)

namespace {

class SavedBoolFeature : public Feature {
    std::string m_id, m_name, m_desc, m_key;
    FeatureCategory m_cat;
    bool* m_globalPtr = nullptr; // optional Global bool mirror
public:
    SavedBoolFeature(
        std::string id, std::string name, std::string desc,
        std::string key, FeatureCategory cat, bool* globalPtr = nullptr
    )
        : m_id(std::move(id)), m_name(std::move(name)), m_desc(std::move(desc)),
          m_key(std::move(key)), m_cat(cat), m_globalPtr(globalPtr) {}

    std::string_view id() const override { return m_id; }
    std::string_view name() const override { return m_name; }
    std::string_view description() const override { return m_desc; }
    FeatureCategory category() const override { return m_cat; }

    void onEnable() override {
        if (!m_key.empty())
            Mod::get()->setSavedValue(m_key, true);
        if (m_globalPtr) *m_globalPtr = true;
    }
    void onDisable() override {
        if (!m_key.empty())
            Mod::get()->setSavedValue(m_key, false);
        if (m_globalPtr) *m_globalPtr = false;
    }
};

void registerBridge(
    std::string id, std::string name, std::string desc,
    std::string key, FeatureCategory cat, bool* globalPtr = nullptr
) {
    auto& fm = FeatureManager::get();
    bool on = false;
    if (!key.empty())
        on = Mod::get()->getSavedValue<bool>(key, false);
    if (globalPtr && *globalPtr)
        on = true;

    fm.registerFeature(std::make_unique<SavedBoolFeature>(
        std::move(id), std::move(name), std::move(desc),
        std::move(key), cat, globalPtr
    ));
    // id string was moved - re-register state by last registered
}

} // namespace

$execute {
    auto& g = Global::get();

    auto add = [&](
        char const* id, char const* name, char const* desc,
        char const* key, FeatureCategory cat, bool* gp = nullptr
    ) {
        auto& fm = FeatureManager::get();
        auto f = std::make_unique<SavedBoolFeature>(id, name, desc, key, cat, gp);
        std::string idCopy = id;
        std::string keyCopy = key ? key : "";
        fm.registerFeature(std::move(f));
        bool on = false;
        if (!keyCopy.empty())
            on = Mod::get()->getSavedValue<bool>(keyCopy, false);
        if (gp && *gp) on = true;
        if (on) fm.setEnabled(idCopy, true);
    };

    add("auto-straight-fly", "Auto Straight Fly", "Hold to keep ship/UFO straight",
        "auto_straight_fly", FeatureCategory::Bot);
    add("auto-wave-spam", "Auto Wave Spam", "Spam clicks in wave",
        "auto_wave_spam", FeatureCategory::Bot);
    add("fake-taps", "Fake Taps", "Show fake tap visuals",
        "faketaps", FeatureCategory::Bot);
    add("layout-mode", "Layout Mode", "Layout mode rendering",
        "macro_layout_mode", FeatureCategory::Visual, &g.layoutMode);
    add("noclip-tint", "Noclip Tint", "Tint when noclipping",
        "macro_noclip_tint", FeatureCategory::Visual);
    add("show-trajectory", "Show Trajectory", "Draw trajectory prediction",
        "", FeatureCategory::Visual, &g.showTrajectory);
    add("frame-stepper", "Frame Stepper", "Step frames in practice",
        "", FeatureCategory::Practice, &g.frameStepper);
    add("tps-bypass", "TPS Bypass", "Custom physics TPS",
        "", FeatureCategory::Bot, &g.tpsEnabled);
    add("autoclicker", "Autoclicker", "Auto click hold/release",
        "", FeatureCategory::Input, &g.autoclicker);
    add("clickbot", "Clickbot", "Play click sounds",
        "clickbot_enabled", FeatureCategory::Bot, &g.clickbotEnabled);
    add("speedhack", "Speedhack", "Change game speed",
        "", FeatureCategory::Utility, &g.speedhackEnabled);
    add("seed-lock", "Seed Lock", "Lock random seed",
        "", FeatureCategory::Bot, &g.seedEnabled);
}

$on_mod(Loaded) {
    FeatureManager::get().initAll();
    log::info("FeatureManager bridges ready ({} features)",
        FeatureManager::get().all().size());
}
