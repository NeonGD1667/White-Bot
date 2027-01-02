#include "../includes.hpp"
#include "../features/FeatureManager.hpp"
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>

// Broadcast game events to FeatureManager (alongside legacy hacks).
// Each callback runs once per game event; no re-entrant Feature hooks into the same event.

class $modify(WBFeatPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool idk) {
        if (!PlayLayer::init(level, idk))
            return false;
        FeatureManager::get().onPlayLayerInit(this);
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        FeatureManager::get().onPlayLayerReset(this);
    }

    void onQuit() {
        FeatureManager::get().onPlayLayerQuit(this);
        PlayLayer::onQuit();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (PlayLayer::get() == this)
            FeatureManager::get().onUpdate(dt);
    }
};

class $modify(WBFeatBaseLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        // Compare via common base type: this is GJBaseGameLayer*; PlayLayer inherits it.
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this) {
            int frame = Global::getCurrentFrame();
            FeatureManager::get().onProcessCommands(this, frame);
        }
    }
};

class $modify(WBFeatPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (auto* pl = PlayLayer::get())
            FeatureManager::get().onPlayLayerPause(pl);
        FeatureManager::get().onPauseLayer(this);
    }

    void onResume(CCObject* sender) {
        PauseLayer::onResume(sender);
        if (auto* pl = PlayLayer::get())
            FeatureManager::get().onPlayLayerResume(pl);
    }
};

// EditorUI::init is the correct lifecycle point for EditorUI* (not LevelEditorLayer*).
// Matches existing DllBotEditorUI pattern in main.cpp (EditorUI has m_editorLayer).
class $modify(WBFeatEditorUI, EditorUI) {
    // Geode / GD 2.207+: EditorUI::init takes LevelEditorLayer*
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer))
            return false;
        FeatureManager::get().onEditorInit(this);
        return true;
    }
};
