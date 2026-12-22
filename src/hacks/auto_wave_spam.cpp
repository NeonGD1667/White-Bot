#include "../includes.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>

class $modify(GJBaseGameLayer) {
    struct Fields {
        int counter = 0;
        bool holding = false;
    };

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        auto* mod = Mod::get();
        if (!mod->getSavedValue<bool>("auto_wave_spam", false)) return;
        if (!PlayLayer::get() || !m_player1) return;

        if (!m_player1->m_isDart) {
            if (m_fields->holding) {
                GJBaseGameLayer::handleButton(false, 1, true);
                m_fields->holding = false;
                m_fields->counter = 0;
            }
            return;
        }

        int holdFor = static_cast<int>(mod->getSavedValue<int64_t>("auto_wave_spam_hold", 1));
        int releaseFor = static_cast<int>(mod->getSavedValue<int64_t>("auto_wave_spam_release", 1));
        if (holdFor < 1) holdFor = 1;
        if (releaseFor < 1) releaseFor = 1;

        m_fields->counter++;
        if (!m_fields->holding) {
            if (m_fields->counter >= releaseFor) {
                GJBaseGameLayer::handleButton(true, 1, true);
                m_fields->holding = true;
                m_fields->counter = 0;
            }
        } else if (m_fields->counter >= holdFor) {
            GJBaseGameLayer::handleButton(false, 1, true);
            m_fields->holding = false;
            m_fields->counter = 0;
        }
    }
};
