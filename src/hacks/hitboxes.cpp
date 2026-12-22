// Hitbox overlay for White Bot.
// Classification approach aligned with common GPL bot toolsets (skkBot lineage);
// implemented for White Bot under AGPL-3.0 with project owner GPL reuse permission.
#include "hitboxes.hpp"
#include "../includes.hpp"

#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

namespace wb::hitboxes {
namespace {
bool g_enabled = false;
bool g_fill = true;
bool g_onDeathOnly = false;

constexpr float kBorder = 0.35f;
constexpr float kFillA = 0.18f;

ccColor4F withFill(ccColor4F c, bool fill) {
    if (!fill) c.a = 0.f;
    else c.a = kFillA;
    return c;
}

enum class Kind { Skip, Solid, Hazard, Passable, Interact, Portal, Player };

Kind classify(GameObject* o) {
    if (!o || o->m_isNoTouch) return Kind::Skip;
    auto t = o->m_objectType;
    if (t == GameObjectType::Hazard || t == GameObjectType::AnimatedHazard)
        return Kind::Hazard;
    if (o->m_isPassable || t == GameObjectType::Breakable)
        return Kind::Passable;
    if (t == GameObjectType::Solid || t == GameObjectType::Slope)
        return Kind::Solid;
    if (t == GameObjectType::CubePortal || t == GameObjectType::ShipPortal ||
        t == GameObjectType::BallPortal || t == GameObjectType::UfoPortal ||
        t == GameObjectType::WavePortal || t == GameObjectType::RobotPortal ||
        t == GameObjectType::SpiderPortal || t == GameObjectType::SwingPortal ||
        t == GameObjectType::DualPortal || t == GameObjectType::SoloPortal ||
        t == GameObjectType::InverseGravityPortal ||
        t == GameObjectType::NormalGravityPortal ||
        t == GameObjectType::GravityTogglePortal ||
        t == GameObjectType::RegularSizePortal ||
        t == GameObjectType::MiniSizePortal ||
        t == GameObjectType::InverseMirrorPortal ||
        t == GameObjectType::NormalMirrorPortal)
        return Kind::Portal;
    if (t == GameObjectType::SecretCoin || t == GameObjectType::UserCoin ||
        t == GameObjectType::Collectible ||
        t == GameObjectType::YellowJumpPad || t == GameObjectType::PinkJumpPad ||
        t == GameObjectType::GravityPad || t == GameObjectType::RedJumpPad ||
        t == GameObjectType::SpiderPad ||
        t == GameObjectType::YellowJumpRing || t == GameObjectType::PinkJumpRing ||
        t == GameObjectType::GravityRing || t == GameObjectType::GreenRing ||
        t == GameObjectType::DropRing || t == GameObjectType::RedJumpRing ||
        t == GameObjectType::CustomRing || t == GameObjectType::DashRing ||
        t == GameObjectType::GravityDashRing || t == GameObjectType::SpiderOrb ||
        t == GameObjectType::TeleportOrb || t == GameObjectType::TeleportPortal ||
        t == GameObjectType::Modifier)
        return Kind::Interact;
    return Kind::Skip;
}

ccColor4F colorFor(Kind k) {
    switch (k) {
        case Kind::Solid:    return {0.05f, 0.20f, 0.95f, 1.f};
        case Kind::Hazard:   return {0.95f, 0.10f, 0.10f, 1.f};
        case Kind::Passable: return {0.10f, 0.85f, 0.95f, 1.f};
        case Kind::Interact: return {0.20f, 0.85f, 0.30f, 1.f};
        case Kind::Portal:   return {0.90f, 0.10f, 0.90f, 1.f};
        case Kind::Player:   return {0.95f, 0.10f, 0.10f, 1.f};
        default:             return {1.f, 1.f, 1.f, 1.f};
    }
}

bool shouldDraw(GJBaseGameLayer* gl) {
    if (g_enabled) return true;
    if (!g_onDeathOnly || !gl) return false;
    if (gl->m_player1 && gl->m_player1->m_isDead) return true;
    if (gl->m_player2 && gl->m_player2->m_isDead) return true;
    return false;
}

void drawObject(CCDrawNode* dn, GameObject* o, bool fill) {
    auto k = classify(o);
    if (k == Kind::Skip) return;
    auto border = colorFor(k);
    auto fillC = withFill(border, fill);
    // Oriented bounding box via object rect
    auto r = o->getObjectRect();
    CCPoint pts[4] = {
        {r.getMinX(), r.getMinY()},
        {r.getMaxX(), r.getMinY()},
        {r.getMaxX(), r.getMaxY()},
        {r.getMinX(), r.getMaxY()},
    };
    dn->drawPolygon(pts, 4, fillC, kBorder, border);
}

void drawPlayer(CCDrawNode* dn, PlayerObject* p, bool fill) {
    if (!p || p->m_isHidden) return;
    auto r = p->getObjectRect();
    auto border = colorFor(Kind::Player);
    auto fillC = withFill(border, fill);
    CCPoint pts[4] = {
        {r.getMinX(), r.getMinY()},
        {r.getMaxX(), r.getMinY()},
        {r.getMaxX(), r.getMaxY()},
        {r.getMinX(), r.getMaxY()},
    };
    dn->drawPolygon(pts, 4, fillC, kBorder, border);
}

} // namespace (helpers)

void paintLayer(GJBaseGameLayer* gl) {
    if (!shouldDraw(gl)) return;
    auto* dn = static_cast<CCDrawNode*>(gl->getChildByID("wb-hitbox-draw"_spr));
    if (!dn) {
        dn = CCDrawNode::create();
        dn->setID("wb-hitbox-draw"_spr);
        dn->setZOrder(9999);
        gl->addChild(dn);
    }
    dn->clear();

    // Prefer objects near the player (screen-local window) to keep FPS stable
    float cx = 0.f, cy = 0.f;
    if (gl->m_player1) {
        auto pp = gl->m_player1->getPosition();
        cx = pp.x; cy = pp.y;
    }
    float const radius = 520.f;
    float const r2 = radius * radius;

    auto consider = [&](GameObject* o) {
        if (!o) return;
        auto op = o->getPosition();
        float dx = op.x - cx, dy = op.y - cy;
        if (dx * dx + dy * dy > r2) return;
        drawObject(dn, o, g_fill);
    };

    if (gl->m_objects) {
        auto* objs = gl->m_objects;
        int const n = objs->count();
        // Always walk full list but early-out by distance
        for (int i = 0; i < n; ++i) {
            if (auto* o = typeinfo_cast<GameObject*>(objs->objectAtIndex(i)))
                consider(o);
        }
    }
    drawPlayer(dn, gl->m_player1, g_fill);
    drawPlayer(dn, gl->m_player2, g_fill);
}

void setEnabled(bool on) { g_enabled = on; }
bool isEnabled() { return g_enabled; }
void setFill(bool on) { g_fill = on; }
void setOnDeathOnly(bool on) { g_onDeathOnly = on; }
} // namespace wb::hitboxes

class $modify(WBHitboxPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        wb::hitboxes::paintLayer(this);
    }
    void onQuit() {
        if (auto* dn = getChildByID("wb-hitbox-draw"_spr))
            dn->removeFromParent();
        PlayLayer::onQuit();
    }
};

class $modify(WBHitboxEditor, LevelEditorLayer) {
    void update(float dt) {
        LevelEditorLayer::update(dt);
        if (wb::hitboxes::isEnabled())
            wb::hitboxes::paintLayer(this);
    }
};
