// M3: additional bot features (independent implementations).
// GPL ecosystem ideas used only as design references; no foreign source pasted.
#include "Feature.hpp"
#include "FeatureManager.hpp"
#include "../global.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

// ---------------------------------------------------------------------------
// Mirror P1 button events onto P2 while recording/playing (2P practice aid)
// ---------------------------------------------------------------------------
class InputMirrorFeature : public Feature {
public:
    std::string_view id() const override { return "input-mirror"; }
    std::string_view name() const override { return "Input Mirror"; }
    std::string_view description() const override {
        return "Mirror player 1 presses to player 2 (dual mode)";
    }
    FeatureCategory category() const override { return FeatureCategory::Input; }

    void onEnable() override {
        Global::get().p2mirror = true;
        Mod::get()->setSavedValue("p2_input_mirror", true);
    }
    void onDisable() override {
        Global::get().p2mirror = false;
        Mod::get()->setSavedValue("p2_input_mirror", false);
    }
    // Mirroring is applied in main.cpp handleButton when g.p2mirror is set.
};

// ---------------------------------------------------------------------------
// Ignore human input while a macro is playing
// ---------------------------------------------------------------------------
class IgnoreUserInputFeature : public Feature {
public:
    std::string_view id() const override { return "ignore-user-input"; }
    std::string_view name() const override { return "Ignore User Input"; }
    std::string_view description() const override {
        return "Block keyboard/controller input while macro is playing";
    }
    FeatureCategory category() const override { return FeatureCategory::Input; }

    void onEnable() override {
        Mod::get()->setSavedValue("macro_ignore_inputs", true);
    }
    void onDisable() override {
        Mod::get()->setSavedValue("macro_ignore_inputs", false);
    }
};

// ---------------------------------------------------------------------------
// Auto-restart attempt when dying during recording
// ---------------------------------------------------------------------------
class AutoRestartRecordFeature : public Feature {
public:
    std::string_view id() const override { return "auto-restart-record"; }
    std::string_view name() const override { return "Auto Restart (Record)"; }
    std::string_view description() const override {
        return "Restart the attempt automatically after death while recording";
    }
    FeatureCategory category() const override { return FeatureCategory::Bot; }

    void onEnable() override {
        Mod::get()->setSavedValue("macro_auto_restart_record", true);
    }
    void onDisable() override {
        Mod::get()->setSavedValue("macro_auto_restart_record", false);
    }
};

// ---------------------------------------------------------------------------
// On-screen frame counter during play / record
// ---------------------------------------------------------------------------
class FrameCounterFeature : public Feature {
    Ref<CCLabelBMFont> m_label;
public:
    std::string_view id() const override { return "frame-counter"; }
    std::string_view name() const override { return "Frame Counter"; }
    std::string_view description() const override {
        return "Show current macro frame on screen";
    }
    FeatureCategory category() const override { return FeatureCategory::Visual; }

    void onDisable() override {
        if (m_label) {
            m_label->removeFromParent();
            m_label = nullptr;
        }
    }

    void onPlayLayerInit(PlayLayer* pl) override {
        if (!isEnabled() || !pl) return;
        if (m_label) m_label->removeFromParent();
        m_label = CCLabelBMFont::create("0", "bigFont.fnt");
        m_label->setScale(0.35f);
        m_label->setOpacity(180);
        m_label->setAnchorPoint({0.f, 1.f});
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_label->setPosition({10.f, win.height - 10.f});
        m_label->setID("wb-frame-counter"_spr);
        pl->addChild(m_label, 999);
    }

    void onPlayLayerQuit(PlayLayer*) override { onDisable(); }

    void onProcessCommands(GJBaseGameLayer*, int frame) override {
        if (!isEnabled() || !m_label) return;
        m_label->setString(std::to_string(frame).c_str());
    }
};

// ---------------------------------------------------------------------------
// Hold-buffer: treat very short click-release as full click (soft click assist)
// ---------------------------------------------------------------------------
class SoftClickFeature : public Feature {
public:
    std::string_view id() const override { return "soft-click"; }
    std::string_view name() const override { return "Soft Click Filter"; }
    std::string_view description() const override {
        return "Merge ultra-short click/release pairs when recording (settings: soft_click_frames)";
    }
    FeatureCategory category() const override { return FeatureCategory::Input; }

    void onEnable() override {
        Mod::get()->setSavedValue("macro_soft_click", true);
    }
    void onDisable() override {
        Mod::get()->setSavedValue("macro_soft_click", false);
    }
};

// ---------------------------------------------------------------------------
// Playback speed lock independent of global speedhack (flag only; engine reads it)
// ---------------------------------------------------------------------------
class PlaybackSpeedLockFeature : public Feature {
public:
    std::string_view id() const override { return "playback-speed-lock"; }
    std::string_view name() const override { return "Playback Speed Lock"; }
    std::string_view description() const override {
        return "Keep macro playback at 1x even if speedhack is on";
    }
    FeatureCategory category() const override { return FeatureCategory::Bot; }

    void onEnable() override {
        Mod::get()->setSavedValue("macro_playback_speed_lock", true);
    }
    void onDisable() override {
        Mod::get()->setSavedValue("macro_playback_speed_lock", false);
    }
};

$execute {
    auto& fm = FeatureManager::get();
    fm.emplace<InputMirrorFeature>();
    fm.emplace<IgnoreUserInputFeature>();
    fm.emplace<AutoRestartRecordFeature>();
    fm.emplace<FrameCounterFeature>();
    fm.emplace<SoftClickFeature>();
    fm.emplace<PlaybackSpeedLockFeature>();
}

$on_mod(Loaded) {
    // Restore toggles from saved values
    auto& fm = FeatureManager::get();
    auto restore = [&](char const* id, char const* key) {
        if (Mod::get()->getSavedValue<bool>(key, false))
            fm.setEnabled(id, true);
    };
    restore("ignore-user-input", "macro_ignore_inputs");
    restore("auto-restart-record", "macro_auto_restart_record");
    restore("soft-click", "macro_soft_click");
    restore("playback-speed-lock", "macro_playback_speed_lock");
    if (Mod::get()->getSavedValue<bool>("p2_input_mirror", false))
        fm.setEnabled("input-mirror", true);
    if (Mod::get()->getSavedValue<bool>("macro_frame_counter", false))
        fm.setEnabled("frame-counter", true);
}
