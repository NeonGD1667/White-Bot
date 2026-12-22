#include "FeatureManager.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

void FeatureManager::registerFeature(std::unique_ptr<Feature> feature) {
    if (!feature) return;

    std::string id{feature->id()};

    if (m_features.contains(id)) {
        log::warn("Feature '{}' is already registered, skipping", id);
        return;
    }

    feature->m_enabled = feature->enabledByDefault();
    feature->onRegister();

    m_ordered.push_back(feature.get());
    m_features.emplace(std::move(id), std::move(feature));
}

Feature* FeatureManager::get(std::string_view id) {
    auto it = m_features.find(std::string(id));
    return it != m_features.end() ? it->second.get() : nullptr;
}

const Feature* FeatureManager::get(std::string_view id) const {
    auto it = m_features.find(std::string(id));
    return it != m_features.end() ? it->second.get() : nullptr;
}

bool FeatureManager::isEnabled(std::string_view id) const {
    auto* f = get(id);
    return f && f->isEnabled();
}

void FeatureManager::setEnabled(std::string_view id, bool enabled) {
    auto* f = get(id);
    if (!f || !f->canToggle()) return;
    f->setEnabledInternal(enabled);
}

void FeatureManager::toggle(std::string_view id) {
    auto* f = get(id);
    if (!f || !f->canToggle()) return;
    f->setEnabledInternal(!f->isEnabled());
}

void FeatureManager::forEach(std::function<void(Feature*)> fn) {
    for (auto* f : m_ordered) {
        fn(f);
    }
}

void FeatureManager::forEachEnabled(std::function<void(Feature*)> fn) {
    for (auto* f : m_ordered) {
        if (f->isEnabled()) {
            fn(f);
        }
    }
}

void FeatureManager::forEachInCategory(FeatureCategory cat, std::function<void(Feature*)> fn) {
    for (auto* f : m_ordered) {
        if (f->category() == cat) {
            fn(f);
        }
    }
}

void FeatureManager::initAll() {
    if (m_initialized) return;
    m_initialized = true;

    for (auto* f : m_ordered) {
        f->registerSettings();
        f->registerKeybinds();
        f->onInit();

        // If enabled by default, call onEnable
        if (f->isEnabled()) {
            f->onEnable();
        }
    }

    log::info("FeatureManager: initialized {} features", m_ordered.size());
}

void FeatureManager::onUpdate(float dt) {
    forEachEnabled([&](Feature* f) {
        f->onUpdate(dt);
    });
}

void FeatureManager::onPlayLayerInit(PlayLayer* pl) {
    forEachEnabled([&](Feature* f) { f->onPlayLayerInit(pl); });
}

void FeatureManager::onPlayLayerReset(PlayLayer* pl) {
    forEachEnabled([&](Feature* f) { f->onPlayLayerReset(pl); });
}

void FeatureManager::onPlayLayerQuit(PlayLayer* pl) {
    forEachEnabled([&](Feature* f) { f->onPlayLayerQuit(pl); });
}

void FeatureManager::onPlayLayerPause(PlayLayer* pl) {
    forEachEnabled([&](Feature* f) { f->onPlayLayerPause(pl); });
}

void FeatureManager::onPlayLayerResume(PlayLayer* pl) {
    forEachEnabled([&](Feature* f) { f->onPlayLayerResume(pl); });
}

void FeatureManager::onProcessCommands(GJBaseGameLayer* layer, int frame) {
    forEachEnabled([&](Feature* f) {
        f->onProcessCommands(layer, frame);
    });
}

void FeatureManager::onHandleButton(GJBaseGameLayer* layer, bool push, int button, bool player2) {
    forEachEnabled([&](Feature* f) {
        f->onHandleButton(layer, push, button, player2);
    });
}

void FeatureManager::onEditorInit(EditorUI* ui) {
    forEachEnabled([&](Feature* f) { f->onEditorInit(ui); });
}

void FeatureManager::onPauseLayer(PauseLayer* pause) {
    forEachEnabled([&](Feature* f) { f->onPauseLayer(pause); });
}
