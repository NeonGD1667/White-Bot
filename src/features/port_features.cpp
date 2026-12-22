#include "Feature.hpp"
#include "FeatureManager.hpp"
#include "../hacks/hitboxes.hpp"
#include "../includes.hpp"

using namespace geode::prelude;

class HitboxesFeature : public Feature {
public:
    std::string_view id() const override { return "hitboxes"; }
    std::string_view name() const override { return "Show Hitboxes"; }
    std::string_view description() const override {
        return "Draw solid/hazard/portal/player collision boxes";
    }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override {
        wb::hitboxes::setEnabled(true);
        Mod::get()->setSavedValue("macro_hitboxes", true);
    }
    void onDisable() override {
        wb::hitboxes::setEnabled(false);
        Mod::get()->setSavedValue("macro_hitboxes", false);
    }
};

class HitboxOnDeathFeature : public Feature {
public:
    std::string_view id() const override { return "hitboxes-on-death"; }
    std::string_view name() const override { return "Hitboxes On Death"; }
    std::string_view description() const override {
        return "Show hitboxes only after dying";
    }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override {
        wb::hitboxes::setOnDeathOnly(true);
        Mod::get()->setSavedValue("macro_hitboxes_on_death", true);
    }
    void onDisable() override {
        wb::hitboxes::setOnDeathOnly(false);
        Mod::get()->setSavedValue("macro_hitboxes_on_death", false);
    }
};

class HitboxFillFeature : public Feature {
public:
    std::string_view id() const override { return "hitbox-fill"; }
    std::string_view name() const override { return "Hitbox Fill"; }
    std::string_view description() const override { return "Fill hitbox polygons"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    bool enabledByDefault() const override { return true; }
    void onEnable() override {
        wb::hitboxes::setFill(true);
        Mod::get()->setSavedValue("macro_hitbox_fill", true);
    }
    void onDisable() override {
        wb::hitboxes::setFill(false);
        Mod::get()->setSavedValue("macro_hitbox_fill", false);
    }
};

class PracticeMusicFeature : public Feature {
public:
    std::string_view id() const override { return "practice-music"; }
    std::string_view name() const override { return "Practice Music Unlock"; }
    std::string_view description() const override {
        return "Allow level music in practice mode";
    }
    FeatureCategory category() const override { return FeatureCategory::Practice; }
    void onEnable() override { Mod::get()->setSavedValue("macro_practice_music", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_practice_music", false); }
};

class HideAttemptsFeature : public Feature {
public:
    std::string_view id() const override { return "hide-attempts"; }
    std::string_view name() const override { return "Hide Attempts"; }
    std::string_view description() const override { return "Hide attempt counter"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_hide_attempts", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_hide_attempts", false); }
};

class HideProgressFeature : public Feature {
public:
    std::string_view id() const override { return "hide-progress"; }
    std::string_view name() const override { return "Hide Progress %"; }
    std::string_view description() const override { return "Hide progress percentage label"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_hide_progress", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_hide_progress", false); }
};

class HideWaveTrailFeature : public Feature {
public:
    std::string_view id() const override { return "hide-wave-trail"; }
    std::string_view name() const override { return "Hide Wave Trail"; }
    std::string_view description() const override { return "Hide wave mode trail"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_hide_wave_trail", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_hide_wave_trail", false); }
};

class NoParticlesFeature : public Feature {
public:
    std::string_view id() const override { return "no-particles"; }
    std::string_view name() const override { return "No Player Trails"; }
    std::string_view description() const override { return "Hide regular/wave player trails"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_no_particles", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_no_particles", false); }
};

$execute {
    auto& fm = FeatureManager::get();
    fm.emplace<HitboxesFeature>();
    fm.emplace<HitboxOnDeathFeature>();
    fm.emplace<HitboxFillFeature>();
    fm.emplace<PracticeMusicFeature>();
    fm.emplace<HideAttemptsFeature>();
    fm.emplace<HideProgressFeature>();
    fm.emplace<HideWaveTrailFeature>();
    fm.emplace<NoParticlesFeature>();
}

$on_mod(Loaded) {
    auto& fm = FeatureManager::get();
    auto on = [&](char const* id, char const* key) {
        if (Mod::get()->getSavedValue<bool>(key, false))
            fm.setEnabled(id, true);
    };
    on("hitboxes", "macro_hitboxes");
    on("hitboxes-on-death", "macro_hitboxes_on_death");
    if (Mod::get()->getSavedValue<bool>("macro_hitbox_fill", true))
        fm.setEnabled("hitbox-fill", true);
    on("practice-music", "macro_practice_music");
    on("hide-attempts", "macro_hide_attempts");
    on("hide-progress", "macro_hide_progress");
    on("hide-wave-trail", "macro_hide_wave_trail");
    on("no-particles", "macro_no_particles");
}
