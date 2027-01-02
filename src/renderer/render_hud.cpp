#include "../includes.hpp"
#include "renderer.hpp"
#include <Geode/modify/PlayLayer.hpp>

// On-screen HUD while Renderer is recording

namespace {
CCLabelBMFont* g_hudLabel = nullptr;

void ensureHud(PlayLayer* pl) {
    if (g_hudLabel || !pl) return;
    g_hudLabel = CCLabelBMFont::create("REC", "bigFont.fnt");
    g_hudLabel->setScale(0.32f);
    g_hudLabel->setAnchorPoint({0.f, 1.f});
    auto size = CCDirector::get()->getWinSize();
    g_hudLabel->setPosition({8.f, size.height - 8.f});
    g_hudLabel->setOpacity(220);
    pl->addChild(g_hudLabel, 9999);
}

void updateHud() {
    if (!g_hudLabel) return;

    auto& r = Global::get().renderer;

    if (!r.recording) {
        g_hudLabel->setVisible(false);
        return;
    }

    g_hudLabel->setVisible(true);
    g_hudLabel->setString(fmt::format(
        "REC  {}  finish@{}",
        r.renderedFrames.size(),
        r.finishFrame
    ).c_str());
}
}

class $modify(WBRenderHudPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        ensureHud(this);
        updateHud();
    }

    void onQuit() {
        g_hudLabel = nullptr;
        PlayLayer::onQuit();
    }
};
