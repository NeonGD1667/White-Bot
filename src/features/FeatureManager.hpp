#pragma once

#include "Feature.hpp"
#include <memory>
#include <unordered_map>
#include <vector>
#include <string>
#include <functional>

class FeatureManager {
public:
    static FeatureManager& get() {
        static FeatureManager instance;
        return instance;
    }

    // === Registration ===
    void registerFeature(std::unique_ptr<Feature> feature);

    template <typename T, typename... Args>
    T* emplace(Args&&... args) {
        auto ptr = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = ptr.get();
        registerFeature(std::move(ptr));
        return raw;
    }

    // === Access ===
    Feature* get(std::string_view id);
    const Feature* get(std::string_view id) const;

    template <typename T>
    T* getAs(std::string_view id) {
        return dynamic_cast<T*>(get(id));
    }

    bool isEnabled(std::string_view id) const;
    void setEnabled(std::string_view id, bool enabled);
    void toggle(std::string_view id);

    // === Iteration ===
    void forEach(std::function<void(Feature*)> fn);
    void forEachEnabled(std::function<void(Feature*)> fn);
    void forEachInCategory(FeatureCategory cat, std::function<void(Feature*)> fn);

    const std::vector<Feature*>& all() const { return m_ordered; }

    // === Lifecycle broadcast ===
    void initAll();
    void onUpdate(float dt);

    void onPlayLayerInit(PlayLayer* pl);
    void onPlayLayerReset(PlayLayer* pl);
    void onPlayLayerQuit(PlayLayer* pl);
    void onPlayLayerPause(PlayLayer* pl);
    void onPlayLayerResume(PlayLayer* pl);

    void onProcessCommands(GJBaseGameLayer* layer, int frame);
    void onHandleButton(GJBaseGameLayer* layer, bool push, int button, bool player2);

    void onEditorInit(EditorUI* ui);
    void onPauseLayer(PauseLayer* pause);

private:
    FeatureManager() = default;
    FeatureManager(const FeatureManager&) = delete;
    FeatureManager& operator=(const FeatureManager&) = delete;

    std::unordered_map<std::string, std::unique_ptr<Feature>> m_features;
    std::vector<Feature*> m_ordered;          // keeps registration order
    bool m_initialized = false;
};

// ============================================================
//  Convenient registration macro
// ============================================================
// Usage at the bottom of a feature .cpp file:
//
//   REGISTER_FEATURE(FrameStepperFeature);
//
#define REGISTER_FEATURE(ClassName) \
    $execute { \
        FeatureManager::get().emplace<ClassName>(); \
    }
