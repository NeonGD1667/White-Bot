#pragma once
#include "../includes.hpp"
#include <Geode/ui/GeodeUI.hpp>
#include <vector>
#include <string>
#include <Geode/ui/Popup.hpp>

enum class WbTab : int {
    Record = 0,
    Settings,
    Render,
    RenderSettings,
    Index,
    Animation,
    Count
};

struct WbToggleRow {
    std::string label;
    std::string saveKey;
    bool hasPlus = false;
    // tag for plus: 0=none, else opens known settings panel
    int plusId = 0;
};

// NineSlice panel that drifts + continuously fades opacity inside the menu
class WbGlowSlide : public CCNode {
public:
    static WbGlowSlide* create(ccColor3B color, CCSize size, float speed, float fadePeriod);
    bool init(ccColor3B color, CCSize size, float speed, float fadePeriod);
    void update(float dt) override;
    void setBounds(CCRect bounds) { m_bounds = bounds; }
    void setPeakOpacity(GLubyte o) { m_peakOpacity = o; }

private:
    CCScale9Sprite* m_slice = nullptr;
    CCPoint m_vel{40.f, 30.f};
    CCRect m_bounds{0, 0, 100, 100};
    CCSize m_baseSize{80.f, 60.f}; // nominal size
    CCSize m_size{80.f, 60.f};     // current (morphed) size
    float m_fadeT = 0.f;
    float m_fadePeriod = 2.5f;
    float m_morphT = 0.f;          // independent phase for size morph
    float m_morphPeriod = 3.2f;    // seconds per morph cycle
    float m_morphAmount = 0.28f;   // ± fraction of base size
    GLubyte m_peakOpacity = 200;
};

class WbTabMenuLayer : public geode::Popup {
public:
    static WbTabMenuLayer* create();
    static void openMenu(CCObject* = nullptr);

    bool setup() override;
    void onClose(CCObject*) override;

    void selectTab(WbTab tab);
    void onTabBtn(CCObject* sender);
    void onToggle(CCObject* sender);
    void onPlus(CCObject* sender);

    void onRecord(CCObject*);
    void onPlay(CCObject*);
    void onSave(CCObject*);
    void onLoad(CCObject*);
    void onEditor(CCObject*);
    void onFeatures(CCObject*);
    void onOpenIndex(CCObject*);
    void onOpenRenderSettings(CCObject*);
    void onToggleRender(CCObject*);
    void onGeodeSettings(CCObject*);
    void onOpenClassic(CCObject*);
    void onTimeline(CCObject*);
    void onPresets(CCObject*);

protected:
    void clearContent();
    void buildSideTabs();
    void buildRecordTab();
    void buildSettingsTab();
    void buildRenderTab();
    void buildRenderSettingsTab();
    void buildIndexTab();
    void buildAnimationTab();
    void applyMenuChrome();
    void spawnGlowSlides();
    void addToggleGrid(CCMenu* menu, std::vector<WbToggleRow> const& rows,
                       float startY, float colGap = 155.f, float rowGap = 26.f);

    CCNode* m_content = nullptr;
    CCNode* m_glowLayer = nullptr; // behind content, clipped to panel
    CCMenu* m_tabMenu = nullptr;
    CCMenu* m_contentMenu = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_tabButtons;
    WbTab m_tab = WbTab::Record;
    WbGlowSlide* m_slideA = nullptr;
    WbGlowSlide* m_slideB = nullptr;
};
