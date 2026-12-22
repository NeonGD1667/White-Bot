// Visual / practice assists — White Bot first-party hooks.
#include "../includes.hpp"
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

class $modify(WBPracticeMusicGM, GameManager) {
    bool getGameVariable(char const* key) {
        if (key && std::string_view(key) == "0122" &&
            Mod::get()->getSavedValue<bool>("macro_practice_music", false))
            return true;
        return GameManager::getGameVariable(key);
    }
};

class $modify(WBHideAttempts, PlayLayer) {
    void updateAttempts() {
        PlayLayer::updateAttempts();
        if (!Mod::get()->getSavedValue<bool>("macro_hide_attempts", false))
            return;
        if (auto* label = typeinfo_cast<CCNode*>(getChildByID("attempt-label")))
            label->setVisible(false);
    }
};

class $modify(WBHideProgress, PlayLayer) {
    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        if (!Mod::get()->getSavedValue<bool>("macro_hide_progress", false))
            return;
        if (auto* label = typeinfo_cast<CCNode*>(getChildByID("percentage-label")))
            label->setVisible(false);
    }
};

class $modify(WBWaveTrail, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        bool hideWave = Mod::get()->getSavedValue<bool>("macro_hide_wave_trail", false);
        bool hideAll = Mod::get()->getSavedValue<bool>("macro_no_particles", false);
        if (!(hideWave || hideAll)) return;
        // Best-effort: hide known trail children by ID if present
        if (hideWave || hideAll) {
            if (auto* n = getChildByID("wave-trail"))
                n->setVisible(false);
        }
        if (hideAll) {
            if (auto* n = getChildByID("regular-trail"))
                n->setVisible(false);
        }
    }
};
