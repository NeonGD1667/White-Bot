#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include "../features/FeatureManager.hpp"

using namespace geode::prelude;

// Auto-built list of all registered features with toggle switches.
// No hard-coded feature names – driven entirely by FeatureManager.

class FeatureListLayer : public Popup {
public:
    static FeatureListLayer* create();

private:
    bool initMenu();

    ScrollLayer* m_scroll = nullptr;
    CCNode* m_content = nullptr;

    void rebuild();
    CCNode* makeRow(Feature* feature);
    void onToggle(CCObject* sender);
    void onConfigure(CCObject* sender);
    void onCloseBtn(CCObject*);
};