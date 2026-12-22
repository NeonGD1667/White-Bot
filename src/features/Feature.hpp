#pragma once

#include <Geode/Geode.hpp>
#include <string_view>
#include <functional>

using namespace geode::prelude;

class PlayLayer;
class GJBaseGameLayer;
class PauseLayer;
class EditorUI;

enum class FeatureCategory {
    Core,
    Bot,
    Practice,
    Visual,
    Input,
    Render,
    Utility
};

class Feature {
public:
    virtual ~Feature() = default;

    // === Identification ===
    virtual std::string_view id() const = 0;
    virtual std::string_view name() const = 0;
    virtual std::string_view description() const { return ""; }
    virtual FeatureCategory category() const { return FeatureCategory::Utility; }

    // === State ===
    virtual bool enabledByDefault() const { return false; }
    virtual bool canToggle() const { return true; }          // false = always on (core systems)
    bool isEnabled() const { return m_enabled; }

    // === Lifecycle ===
    virtual void onRegister() {}                             // called once when registered
    virtual void onInit() {}                                 // called after all features registered
    virtual void onEnable() {}
    virtual void onDisable() {}
    virtual void onUpdate(float dt) {}

    // === Game Events (override only what you need) ===
    virtual void onPlayLayerInit(PlayLayer* pl) {}
    virtual void onPlayLayerReset(PlayLayer* pl) {}
    virtual void onPlayLayerQuit(PlayLayer* pl) {}
    virtual void onPlayLayerPause(PlayLayer* pl) {}
    virtual void onPlayLayerResume(PlayLayer* pl) {}

    virtual void onProcessCommands(GJBaseGameLayer* layer, int frame) {}
    virtual void onHandleButton(GJBaseGameLayer* layer, bool push, int button, bool player2) {}

    virtual void onEditorInit(EditorUI* ui) {}
    virtual void onPauseLayer(PauseLayer* pause) {}

    // === Settings / Keybinds helpers ===
    virtual void registerSettings() {}                       // add settings if needed
    virtual void registerKeybinds() {}

protected:
    friend class FeatureManager;
    bool m_enabled = false;

    void setEnabledInternal(bool enabled) {
        if (m_enabled == enabled) return;
        m_enabled = enabled;
        if (enabled) onEnable();
        else onDisable();
    }
};
