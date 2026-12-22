#include "FeatureManager.hpp"
#include "../includes.hpp"

// Keep Global flags in sync when FeatureManager toggles (UI may still read Global)

namespace {
void sync(std::string_view id, bool on) {
    auto& g = Global::get();
    if (id == "layout-mode") g.layoutMode = on;
    else if (id == "show-trajectory") g.showTrajectory = on;
    else if (id == "frame-stepper") {
        g.frameStepper = on;
        if (on) Global::frameStepperOn();
        else Global::frameStepperOff();
    }
    else if (id == "tps-bypass") g.tpsEnabled = on;
    else if (id == "autoclicker") g.autoclicker = on;
    else if (id == "clickbot") g.clickbotEnabled = on;
    else if (id == "speedhack") g.speedhackEnabled = on;
    else if (id == "seed-lock") g.seedEnabled = on;
    else if (id == "input-mirror") {
        g.p2mirror = on;
        Mod::get()->setSavedValue("p2_input_mirror", on);
    }
}
}

// Patch FeatureManager setEnabled by listening after toggle from FeatureListLayer
// FeatureListLayer calls FeatureManager::toggle which calls setEnabled.

// Provide explicit API used by FeatureListLayer after toggle:
void wbSyncFeatureToGlobal(std::string_view id, bool enabled) {
    sync(id, enabled);
}
