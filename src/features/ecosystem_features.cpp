// Ecosystem features pack — independent implementations inspired by common GD bot toolsets
// (ReplayBot / skkBot / xdBot-class feature matrices). No third-party source pasted.
#include "Feature.hpp"
#include "FeatureManager.hpp"
#include "../global.hpp"
#include "../includes.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

namespace {

class ShowCoordsFeature : public Feature {
    Ref<CCLabelBMFont> m_label;
public:
    std::string_view id() const override { return "show-coords"; }
    std::string_view name() const override { return "Show Coordinates"; }
    std::string_view description() const override { return "HUD: player X/Y position"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }

    void onDisable() override {
        if (m_label) { m_label->removeFromParent(); m_label = nullptr; }
        Mod::get()->setSavedValue("macro_show_coords", false);
    }
    void onEnable() override {
        Mod::get()->setSavedValue("macro_show_coords", true);
    }
    void onPlayLayerInit(PlayLayer* pl) override {
        if (!isEnabled() || !pl) return;
        if (m_label) m_label->removeFromParent();
        m_label = CCLabelBMFont::create("0, 0", "chatFont.fnt");
        m_label->setScale(0.45f);
        m_label->setOpacity(200);
        m_label->setAnchorPoint({0.f, 0.f});
        m_label->setPosition({8.f, 8.f});
        m_label->setID("wb-coords"_spr);
        pl->addChild(m_label, 999);
    }
    void onPlayLayerQuit(PlayLayer*) override {
        if (m_label) { m_label->removeFromParent(); m_label = nullptr; }
    }
    void onUpdate(float) override {
        if (!isEnabled() || !m_label) return;
        auto* pl = PlayLayer::get();
        if (!pl || !pl->m_player1) return;
        auto p = pl->m_player1->getPosition();
        m_label->setString(fmt::format("{:.1f}, {:.1f}", p.x, p.y).c_str());
    }
};

class SafeModeFeature : public Feature {
public:
    std::string_view id() const override { return "safe-mode"; }
    std::string_view name() const override { return "Safe Mode"; }
    std::string_view description() const override {
        return "Force safe mode (no progress submit) while bot active";
    }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override {
        Global::get().safeMode = true;
        Mod::get()->setSavedValue("macro_force_safe_mode", true);
    }
    void onDisable() override {
        Mod::get()->setSavedValue("macro_force_safe_mode", false);
    }
    void onUpdate(float) override {
        if (isEnabled()) Global::get().safeMode = true;
    }
};

class InstantRespawnFeature : public Feature {
public:
    std::string_view id() const override { return "instant-respawn"; }
    std::string_view name() const override { return "Instant Respawn"; }
    std::string_view description() const override { return "Minimize death respawn delay"; }
    FeatureCategory category() const override { return FeatureCategory::Practice; }
    void onEnable() override {
        Mod::get()->setSavedValue("respawn_time_enabled", true);
        Mod::get()->setSavedValue("respawn_time", 0.0);
    }
    void onDisable() override {
        // leave user's prior value; only clear our "force" marker
        Mod::get()->setSavedValue("macro_instant_respawn", false);
    }
};

class NoDeathEffectFeature : public Feature {
public:
    std::string_view id() const override { return "no-death-effect"; }
    std::string_view name() const override { return "No Death Effect"; }
    std::string_view description() const override { return "Disable death explosion visuals"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_no_death_effect", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_no_death_effect", false); }
};

class NoRespawnFlashFeature : public Feature {
public:
    std::string_view id() const override { return "no-respawn-flash"; }
    std::string_view name() const override { return "No Respawn Flash"; }
    std::string_view description() const override { return "Disable respawn flash effect"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_no_respawn_flash", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_no_respawn_flash", false); }
};

class NoclipFeature : public Feature {
public:
    std::string_view id() const override { return "noclip"; }
    std::string_view name() const override { return "Noclip"; }
    std::string_view description() const override { return "Ignore solid collisions (both players)"; }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override { Mod::get()->setSavedValue("macro_noclip", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_noclip", false); }
};

class NoclipP1Feature : public Feature {
public:
    std::string_view id() const override { return "noclip-p1"; }
    std::string_view name() const override { return "Noclip P1"; }
    std::string_view description() const override { return "Noclip player 1 only"; }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override { Mod::get()->setSavedValue("macro_noclip_p1", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_noclip_p1", false); }
};

class NoclipP2Feature : public Feature {
public:
    std::string_view id() const override { return "noclip-p2"; }
    std::string_view name() const override { return "Noclip P2"; }
    std::string_view description() const override { return "Noclip player 2 only"; }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override { Mod::get()->setSavedValue("macro_noclip_p2", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_noclip_p2", false); }
};

class ConfirmExitFeature : public Feature {
public:
    std::string_view id() const override { return "confirm-exit"; }
    std::string_view name() const override { return "Confirm Exit"; }
    std::string_view description() const override { return "Ask before leaving a level while bot is active"; }
    FeatureCategory category() const override { return FeatureCategory::Utility; }
    bool enabledByDefault() const override { return true; }
    void onEnable() override { Mod::get()->setSavedValue("macro_confirm_on_exit", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_confirm_on_exit", false); }
};

class AccuracyInputFeature : public Feature {
public:
    std::string_view id() const override { return "accuracy-input"; }
    std::string_view name() const override { return "Accuracy: Input Fixes"; }
    std::string_view description() const override { return "Prefer input-accurate macro fixes"; }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override {
        auto& g = Global::get();
        g.inputFixes = true;
        g.frameFixes = false;
        Mod::get()->setSavedValue<std::string>("macro_accuracy", "Input Fixes");
    }
};

class AccuracyFrameFeature : public Feature {
public:
    std::string_view id() const override { return "accuracy-frame"; }
    std::string_view name() const override { return "Accuracy: Frame Fixes"; }
    std::string_view description() const override { return "Prefer frame-fix macro corrections"; }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override {
        auto& g = Global::get();
        g.frameFixes = true;
        g.inputFixes = false;
        Mod::get()->setSavedValue<std::string>("macro_accuracy", "Frame Fixes");
    }
};

class HidePauseButtonFeature : public Feature {
public:
    std::string_view id() const override { return "hide-pause-button"; }
    std::string_view name() const override { return "Hide Pause Button"; }
    std::string_view description() const override { return "Hide in-game pause button (setting flag)"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onEnable() override { Mod::get()->setSavedValue("macro_hide_pause_button", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_hide_pause_button", false); }
};

class LockDeltaFeature : public Feature {
public:
    std::string_view id() const override { return "lock-delta"; }
    std::string_view name() const override { return "Lock Delta Time"; }
    std::string_view description() const override {
        return "Clamp scheduler dt while playing macros (more stable playback)";
    }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override { Mod::get()->setSavedValue("macro_lock_delta", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_lock_delta", false); }
};

class ShowTPSFeature : public Feature {
    Ref<CCLabelBMFont> m_label;
public:
    std::string_view id() const override { return "show-tps"; }
    std::string_view name() const override { return "Show TPS"; }
    std::string_view description() const override { return "HUD: current physics TPS estimate"; }
    FeatureCategory category() const override { return FeatureCategory::Visual; }
    void onDisable() override {
        if (m_label) { m_label->removeFromParent(); m_label = nullptr; }
    }
    void onPlayLayerInit(PlayLayer* pl) override {
        if (!isEnabled() || !pl) return;
        m_label = CCLabelBMFont::create("TPS", "chatFont.fnt");
        m_label->setScale(0.4f);
        m_label->setAnchorPoint({1.f, 0.f});
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_label->setPosition({win.width - 8.f, 8.f});
        m_label->setID("wb-tps"_spr);
        pl->addChild(m_label, 999);
    }
    void onPlayLayerQuit(PlayLayer*) override { onDisable(); }
    void onUpdate(float dt) override {
        if (!isEnabled() || !m_label || dt <= 0.f) return;
        float tps = 1.f / dt;
        m_label->setString(fmt::format("{:.0f} TPS", tps).c_str());
    }
};

class AppendLoadFeature : public Feature {
public:
    std::string_view id() const override { return "append-on-load"; }
    std::string_view name() const override { return "Append Macro On Load"; }
    std::string_view description() const override {
        return "When loading a macro, append inputs instead of replacing (flag for load UI)";
    }
    FeatureCategory category() const override { return FeatureCategory::Utility; }
    void onEnable() override { Mod::get()->setSavedValue("macro_append_on_load", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_append_on_load", false); }
};

class StartFromZeroFeature : public Feature {
public:
    std::string_view id() const override { return "start-from-zero"; }
    std::string_view name() const override { return "Start Playback From Zero"; }
    std::string_view description() const override { return "Always reset action index to 0 on play"; }
    FeatureCategory category() const override { return FeatureCategory::Bot; }
    void onEnable() override { Mod::get()->setSavedValue("macro_start_from_zero", true); }
    void onDisable() override { Mod::get()->setSavedValue("macro_start_from_zero", false); }
};

} // namespace

$execute {
    auto& fm = FeatureManager::get();
    fm.emplace<ShowCoordsFeature>();
    fm.emplace<ShowTPSFeature>();
    fm.emplace<SafeModeFeature>();
    fm.emplace<InstantRespawnFeature>();
    fm.emplace<NoDeathEffectFeature>();
    fm.emplace<NoRespawnFlashFeature>();
    fm.emplace<NoclipFeature>();
    fm.emplace<NoclipP1Feature>();
    fm.emplace<NoclipP2Feature>();
    fm.emplace<ConfirmExitFeature>();
    fm.emplace<AccuracyInputFeature>();
    fm.emplace<AccuracyFrameFeature>();
    fm.emplace<HidePauseButtonFeature>();
    fm.emplace<LockDeltaFeature>();
    fm.emplace<AppendLoadFeature>();
    fm.emplace<StartFromZeroFeature>();
}

$on_mod(Loaded) {
    auto& fm = FeatureManager::get();
    auto on = [&](char const* id, char const* key) {
        if (Mod::get()->getSavedValue<bool>(key, false))
            fm.setEnabled(id, true);
    };
    on("show-coords", "macro_show_coords");
    on("safe-mode", "macro_force_safe_mode");
    on("no-death-effect", "macro_no_death_effect");
    on("no-respawn-flash", "macro_no_respawn_flash");
    on("noclip", "macro_noclip");
    on("noclip-p1", "macro_noclip_p1");
    on("noclip-p2", "macro_noclip_p2");
    on("confirm-exit", "macro_confirm_on_exit");
    on("hide-pause-button", "macro_hide_pause_button");
    on("lock-delta", "macro_lock_delta");
    on("append-on-load", "macro_append_on_load");
    on("start-from-zero", "macro_start_from_zero");
}
