#pragma once
#include <Geode/Geode.hpp>
#include <cmath>

// Shared by the new and classic menus: morphing background shapes.
namespace wb::fx {
using namespace geode::prelude;

class MorphBackground : public CCNode {
    struct Blob {
        cocos2d::extension::CCScale9Sprite* sprite;
        CCPoint velocity;
        float phase;
    };
    std::vector<Blob> m_blobs;
    float m_time = 0.f;

    bool init(CCSize size, float strength) {
        if (!CCNode::init()) return false;
        m_strength = strength;
        this->setContentSize(size);
        this->setAnchorPoint({0.5f, 0.5f});

        for (int i = 0; i < 6; ++i) {
            auto* sprite = cocos2d::extension::CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
            if (!sprite) return false;
            sprite->setContentSize({160.f, 160.f});
            sprite->setPosition({size.width * (0.15f + 0.14f * i), size.height * (i % 2 ? 0.68f : 0.32f)});
            this->addChild(sprite);
            float angle = 0.9f + i * 1.7f;
            m_blobs.push_back({sprite, ccp(std::cos(angle), std::sin(angle)) * (18.f + 4.f * i), i * 1.3f});
        }
        this->scheduleUpdate();
        this->update(0.f);
        return true;
    }

    void update(float dt) override {
        m_time += dt;
        auto* mod = Mod::get();
        auto one = mod->getSettingValue<ccColor3B>("menu_glow_color_blue");
        auto two = mod->getSettingValue<ccColor3B>("menu_glow_color_violet");
        int opacity = static_cast<int>(mod->getSettingValue<int64_t>("menu_glow_opacity") * m_strength);
        auto size = this->getContentSize();

        for (auto& blob : m_blobs) {
            float t = m_time + blob.phase;
            auto pos = blob.sprite->getPosition() + blob.velocity * dt;
            if (pos.x < 30.f || pos.x > size.width - 30.f) blob.velocity.x = -blob.velocity.x;
            if (pos.y < 30.f || pos.y > size.height - 30.f) blob.velocity.y = -blob.velocity.y;
            blob.sprite->setPosition({
                std::clamp(pos.x, 30.f, size.width - 30.f),
                std::clamp(pos.y, 30.f, size.height - 30.f)});

            // Different periods per axis make the shape stretch, not just zoom
            blob.sprite->setScaleX(0.36f + 0.18f * std::sin(t * 1.3f));
            blob.sprite->setScaleY(0.36f + 0.18f * std::sin(t * 0.9f + 2.f));
            blob.sprite->setSkewX(18.f * std::sin(t * 0.7f));
            blob.sprite->setRotation(t * 14.f);

            float mix = 0.5f + 0.5f * std::sin(t * 0.8f);
            auto channel = [mix](GLubyte a, GLubyte b) {
                return static_cast<GLubyte>(a + (b - a) * mix);
            };
            blob.sprite->setColor({channel(one.r, two.r), channel(one.g, two.g), channel(one.b, two.b)});
            blob.sprite->setOpacity(static_cast<GLubyte>(std::clamp(opacity, 0, 255)));
        }
    }

    float m_strength = 0.3f;

public:
    static MorphBackground* create(CCSize size, float strength) {
        auto* ret = new MorphBackground();
        if (ret->init(size, strength)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// Clipped to the popup so the shapes never leave it
inline CCNode* background(CCSize popup, float strength) {
    CCSize area{popup.width - 16.f, popup.height - 16.f};
    auto* stencil = CCLayerColor::create({255, 255, 255, 255}, area.width, area.height);
    auto* clip = CCClippingNode::create(stencil);
    auto* shapes = MorphBackground::create(area, strength);
    if (!stencil || !clip || !shapes) return nullptr;
    clip->setContentSize(area);
    clip->setAnchorPoint({0.5f, 0.5f});
    clip->ignoreAnchorPointForPosition(false);
    shapes->setPosition({area.width / 2, area.height / 2});
    clip->addChild(shapes);
    clip->setID("wb-morph-background");
    return clip;
}

}
