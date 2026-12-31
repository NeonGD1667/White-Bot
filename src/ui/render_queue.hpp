#pragma once
#include <Geode/Geode.hpp>
#include "../includes.hpp"

// Renders several macros of the current level one after another.
namespace wb::queue {
using namespace geode::prelude;

inline std::vector<Macro> items;
inline size_t next = 0;
inline bool running = false;
inline int settle = 0; // frames to wait between steps

inline void notify(std::string const& text, NotificationIcon icon = NotificationIcon::Info) {
    Notification::create(text.c_str(), icon)->show();
}

inline void add() {
    auto& g = Global::get();
    if (running) return notify("The queue is running", NotificationIcon::Warning);
    if (g.macro.inputs.empty()) return notify("Load a macro first", NotificationIcon::Warning);
    items.push_back(g.macro);
    notify(fmt::format("Queued {} macro(s)", items.size()), NotificationIcon::Success);
}

inline void startNext() {
    auto& g = Global::get();
    auto* pl = PlayLayer::get();
    g.macro = items[next++];
    g.currentAction = 0;
    g.currentFrameFix = 0;
    if (g.state != state::playing) Macro::togglePlaying();
    if (auto* end = pl->getParent()->getChildByType<EndLevelLayer>(0)) end->removeFromParent();
    if (auto* end = pl->getChildByType<EndLevelLayer>(0)) end->removeFromParent();
    pl->resetLevelFromStart();
    notify(fmt::format("Rendering {}/{}", next, items.size()));
    if (!Renderer::toggle() && !g.renderer.recording) {
        running = false;
        notify("Render queue stopped: render did not start", NotificationIcon::Error);
    }
}

inline void tick() {
    if (!running) return;
    auto& r = Global::get().renderer;
    if (!PlayLayer::get()) { // the player left the level
        running = false;
        return notify("Render queue cancelled", NotificationIcon::Warning);
    }
    // Wait for the encoder thread and audio mixing of the previous video
    if (r.recording || r.recordingAudio || r.busy) settle = 120;
    else if (settle > 0) --settle;
    else if (next < items.size()) startNext();
    else {
        running = false;
        items.clear();
        return notify("Render queue finished", NotificationIcon::Success);
    }
    if (running) queueInMainThread([] { tick(); });
}

inline void run() {
    if (running) {
        running = false;
        return notify("Queue will stop after this video");
    }
    if (items.empty()) return notify("The queue is empty", NotificationIcon::Warning);
    auto* pl = PlayLayer::get();
    if (!pl) return notify("Open the level first", NotificationIcon::Warning);

    // Close the White Bot menu and the pause menu
    auto* scene = CCDirector::sharedDirector()->getRunningScene();
    if (auto* pause = scene->getChildByType<PauseLayer>(0)) pause->onResume(nullptr);
    next = 0;
    settle = 30;
    running = true;
    queueInMainThread([] { tick(); });
}

}
