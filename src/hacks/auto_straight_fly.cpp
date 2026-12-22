#include "../includes.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>

class $modify(GJBaseGameLayer) {
    struct Fields {
        bool holding = false;
    };

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        auto* mod = Mod::get();
        if (!mod->getSavedValue<bool>("auto_straight_fly", false)) return;
        if (!PlayLayer::get() || !m_player1) return;

        auto* p = m_player1;
        if (!(p->m_isShip || p->m_isBird)) {
            if (m_fields->holding) {
                GJBaseGameLayer::handleButton(false, 1, true);
                m_fields->holding = false;
            }
            return;
        }

        float strength = mod->getSavedValue<float>("auto_straight_fly_strength", 1.f);
        bool wantHold = p->m_yVelocity < -0.35f * strength;

        if (wantHold && !m_fields->holding) {
            GJBaseGameLayer::handleButton(true, 1, true);
            m_fields->holding = true;
        } else if (!wantHold && m_fields->holding) {
            GJBaseGameLayer::handleButton(false, 1, true);
            m_fields->holding = false;
        }
    }
};
