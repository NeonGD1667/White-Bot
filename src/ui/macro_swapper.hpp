#pragma once

#include "../includes.hpp"

class MacroSwapperLayer : public geode::Popup {
public:
    static MacroSwapperLayer* create();
    static void open();

    bool setup();

    void onChooseSlot1(CCObject*);
    void onChooseSlot2(CCObject*);
    void onClearSlot1(CCObject*);
    void onClearSlot2(CCObject*);
    void onLoadSlot1(CCObject*);
    void onLoadSlot2(CCObject*);

    void refresh();
    static void handleHotkey();

private:
    CCLabelBMFont* m_slot1Label = nullptr;
    CCLabelBMFont* m_slot2Label = nullptr;
    CCLabelBMFont* m_activeLabel = nullptr;

    void chooseSlot(int slot);
    void onPickFinished(file::PickResult result, int slot);
    void clearSlot(int slot);
    static bool loadSlot(int slot, bool notify = true);
    static std::string slotPath(int slot);
    static std::string slotName(int slot);
};
