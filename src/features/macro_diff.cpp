
// Macro Diff — compare current Global macro vs last autosave / loaded snapshot
#include "Feature.hpp"
#include "FeatureManager.hpp"
#include "../includes.hpp"
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

namespace {
std::vector<input> g_snapshot;
bool g_hasSnapshot = false;
}

class MacroDiffFeature : public Feature {
public:
    std::string_view id() const override { return "macro-diff"; }
    std::string_view name() const override { return "Macro Diff Snapshot"; }
    std::string_view description() const override {
        return "Snapshot macro; later show input-count / frame delta vs current";
    }
    FeatureCategory category() const override { return FeatureCategory::Utility; }

    void onEnable() override {
        auto& g = Global::get();
        g_snapshot = g.macro.inputs;
        g_hasSnapshot = true;
        size_t n = g_snapshot.size();
        int last = n ? g_snapshot.back().frame : 0;
        Notification::create(
            fmt::format("Snapshot: {} inputs, last frame {}", n, last),
            NotificationIcon::Info
        )->show();
        // one-shot: disable after snapshot
        setEnabledInternal(false);
    }
};

class MacroDiffShowFeature : public Feature {
public:
    std::string_view id() const override { return "macro-diff-show"; }
    std::string_view name() const override { return "Show Macro Diff"; }
    std::string_view description() const override {
        return "Compare current macro to last snapshot";
    }
    FeatureCategory category() const override { return FeatureCategory::Utility; }

    void onEnable() override {
        auto& g = Global::get();
        if (!g_hasSnapshot) {
            Notification::create("No snapshot — enable Macro Diff Snapshot first",
                                 NotificationIcon::Warning)->show();
        } else {
            int curLast = g.macro.inputs.empty() ? 0 : g.macro.inputs.back().frame;
            int snapLast = g_snapshot.empty() ? 0 : g_snapshot.back().frame;
            int dCount = static_cast<int>(g.macro.inputs.size()) - static_cast<int>(g_snapshot.size());
            int dFrame = curLast - snapLast;
            Notification::create(
                fmt::format("Δ inputs {:+} | Δ last-frame {:+}", dCount, dFrame),
                NotificationIcon::Info
            )->show();
        }
        setEnabledInternal(false);
    }
};

$execute {
    auto& fm = FeatureManager::get();
    fm.emplace<MacroDiffFeature>();
    fm.emplace<MacroDiffShowFeature>();
}
