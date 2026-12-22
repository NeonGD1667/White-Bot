#include "../includes.hpp"
#include "FeatureListLayer.hpp"
#include "record_layer.hpp"
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

void wbOpenFeatureList() {
    if (auto* layer = FeatureListLayer::create())
        layer->show();
}

class $modify(WBFeaturePause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto* menu = this->getChildByType<CCMenu>(0);
        if (!menu) return;

        auto* spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!spr) return;
        spr->setScale(0.65f);

        auto* btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(WBFeaturePause::onWBFeatures)
        );
        // place roughly above center – adjust per layout
        auto win = CCDirector::get()->getWinSize();
        btn->setPosition(menu->convertToNodeSpace({win.width - 40.f, win.height - 40.f}));
        menu->addChild(btn);
    }

    void onWBFeatures(CCObject*) {
        wbOpenFeatureList();
    }
};
