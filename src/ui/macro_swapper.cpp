#include "macro_swapper.hpp"

#include "record_layer.hpp"

#include <Geode/loader/Log.hpp>

namespace {
constexpr char const* kSlot1Key = "macro_swap_slot_1";
constexpr char const* kSlot2Key = "macro_swap_slot_2";
constexpr char const* kActiveSlotKey = "macro_swap_active_slot";

std::string basename(asp::fs::Path const& path) {
    return wbfs::filename(path);
}

void showLoadError(std::string const& message) {
    FLAlertLayer::create("Macro Swapper", message.c_str(), "Ok")->show();
}

// Macro::readFile() supports the global "append on load" option. A swap must
// always replace the active replay, so isolate the read from the current macro.
Macro::LoadResult readStandaloneMacro(asp::fs::Path const& path, Macro& out) {
    auto& global = Global::get();
    struct MacroRestore {
        Global& global;
        Macro previous;
        explicit MacroRestore(Global& value)
            : global(value), previous(value.macro) {
            global.macro = Macro{};
        }
        ~MacroRestore() {
            global.macro = std::move(previous);
        }
    } restore(global);

    return Macro::readFile(path, out);
}
}

MacroSwapperLayer* MacroSwapperLayer::create() {
    auto* ret = new MacroSwapperLayer();
    if (ret->init(310.f, 205.f, Utils::getTexture().c_str())) {
        if (!ret->setup()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

void MacroSwapperLayer::open() {
    auto* popup = create();
    if (popup)
        popup->show();
}

void MacroSwapperLayer::handleHotkey() {
    int active = Mod::get()->getSavedValue<int>(kActiveSlotKey, -1);
    int target = active == 0 ? 1 : 0;
    if (active == -1) {
        if (slotPath(0).empty() && !slotPath(1).empty())
            target = 1;
    }
    if (slotPath(0).empty() && slotPath(1).empty()) {
        open();
        return;
    }
    loadSlot(target);
}

std::string MacroSwapperLayer::slotPath(int slot) {
    auto key = slot == 0 ? kSlot1Key : kSlot2Key;
    return Mod::get()->getSavedValue<std::string>(key, "");
}

std::string MacroSwapperLayer::slotName(int slot) {
    auto raw = slotPath(slot);
    if (raw.empty())
        return "Not assigned";

    asp::fs::Path path(raw);
    if (!asp::fs::exists(path))
        return "File not found";

    return basename(path);
}

bool MacroSwapperLayer::setup() {
    setTitle("Macro Swapper");

    auto* menu = CCMenu::create();
    // Positions below are relative to the popup center
    auto* root = CCNode::create();
    root->setPosition({m_size.width / 2.f, m_size.height / 2.f});
    m_mainLayer->addChild(root);

    menu->setPosition({0.f, 0.f});
    root->addChild(menu);

    auto addLabel = [root](char const* text, cocos2d::CCPoint pos, float scale = 0.55f) {
        auto* label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(scale);
        label->setPosition(pos);
        root->addChild(label);
        return label;
    };

    addLabel("Slot 1", {-104.f, 66.f}, 0.55f);
    addLabel("Slot 2", {-104.f, 8.f}, 0.55f);

    m_slot1Label = addLabel("Not assigned", {12.f, 66.f}, 0.43f);
    m_slot2Label = addLabel("Not assigned", {12.f, 8.f}, 0.43f);

    auto addButton = [menu, this](char const* text, cocos2d::CCPoint pos, cocos2d::SEL_MenuHandler callback) {
        auto* sprite = ButtonSprite::create(text);
        sprite->setScale(0.55f);
        auto* item = CCMenuItemSpriteExtra::create(sprite, this, callback);
        item->setPosition(pos);
        menu->addChild(item);
        return item;
    };

    addButton("Choose", {-105.f, 42.f}, menu_selector(MacroSwapperLayer::onChooseSlot1));
    addButton("Load", {-25.f, 42.f}, menu_selector(MacroSwapperLayer::onLoadSlot1));
    addButton("Clear", {55.f, 42.f}, menu_selector(MacroSwapperLayer::onClearSlot1));

    addButton("Choose", {-105.f, -16.f}, menu_selector(MacroSwapperLayer::onChooseSlot2));
    addButton("Load", {-25.f, -16.f}, menu_selector(MacroSwapperLayer::onLoadSlot2));
    addButton("Clear", {55.f, -16.f}, menu_selector(MacroSwapperLayer::onClearSlot2));

    m_activeLabel = addLabel("F6: Swap between slots", {0.f, -66.f}, 0.48f);
    refresh();
    return true;
}

void MacroSwapperLayer::refresh() {
    if (m_slot1Label) {
        auto value = slotName(0);
        m_slot1Label->setString(value.c_str());
        m_slot1Label->limitLabelWidth(125.f, 0.48f, 0.01f);
    }
    if (m_slot2Label) {
        auto value = slotName(1);
        m_slot2Label->setString(value.c_str());
        m_slot2Label->limitLabelWidth(125.f, 0.48f, 0.01f);
    }
    if (m_activeLabel) {
        int active = Mod::get()->getSavedValue<int>(kActiveSlotKey, -1);
        std::string value = active == 0 ? "Active: Slot 1 | F6: Swap" :
                            active == 1 ? "Active: Slot 2 | F6: Swap" :
                                          "F6: Load Slot 1";
        m_activeLabel->setString(value.c_str());
    }
}

void MacroSwapperLayer::onChooseSlot1(CCObject*) { chooseSlot(0); }
void MacroSwapperLayer::onChooseSlot2(CCObject*) { chooseSlot(1); }
void MacroSwapperLayer::onClearSlot1(CCObject*) { clearSlot(0); }
void MacroSwapperLayer::onClearSlot2(CCObject*) { clearSlot(1); }

void MacroSwapperLayer::onLoadSlot1(CCObject*) {
    if (loadSlot(0))
        refresh();
}

void MacroSwapperLayer::onLoadSlot2(CCObject*) {
    if (loadSlot(1))
        refresh();
}

void MacroSwapperLayer::chooseSlot(int slot) {
    file::FilePickOptions::Filter filter;
    filter.description = "Macro Files";
    filter.files = {
        "*.gdr", "*.gdr2", "*.wbr", "*.xd", "*.json",
        "*.slc2", "*.slc3", "*.hydro", "*.oxy", "*.txt"
    };

    geode::async::spawn(
        file::pick(file::PickMode::OpenFile, {dirs::getGameDir(), {filter}}),
        [this, slot](file::PickResult result) {
            onPickFinished(std::move(result), slot);
        }
    );
}

void MacroSwapperLayer::onPickFinished(file::PickResult result, int slot) {
    if (!result.isOk() || !result.unwrap().has_value())
        return;

    auto path = result.unwrap().value();
    Macro test;
    auto loaded = readStandaloneMacro(path, test);
    if (!loaded.ok || test.inputs.empty()) {
        std::string message = loaded.message.empty()
            ? "This file does not contain a playable macro."
            : "Unable to read this macro (ID " + std::to_string(loaded.errorId) + "):\n" + loaded.message;
        showLoadError(message);
        return;
    }

    Mod::get()->setSavedValue<std::string>(
        slot == 0 ? kSlot1Key : kSlot2Key,
        path.string()
    );
    refresh();
    Notification::create(
        slot == 0 ? "Slot 1 Assigned" : "Slot 2 Assigned",
        NotificationIcon::Success
    )->show();
}

void MacroSwapperLayer::clearSlot(int slot) {
    Mod::get()->setSavedValue<std::string>(
        slot == 0 ? kSlot1Key : kSlot2Key,
        ""
    );
    refresh();
}

bool MacroSwapperLayer::loadSlot(int slot, bool notify) {
    auto raw = slotPath(slot);
    if (raw.empty()) {
        if (notify)
            showLoadError(slot == 0 ? "Slot 1 has no macro assigned." : "Slot 2 has no macro assigned.");
        return false;
    }

    asp::fs::Path path(raw);
    if (!asp::fs::exists(path)) {
        if (notify)
            showLoadError("The assigned macro file no longer exists. Reassign this slot.");
        return false;
    }

    if (Global::hasIncompatibleMods())
        return false;

    Macro nextMacro;
    auto result = readStandaloneMacro(path, nextMacro);
    if (!result.ok || nextMacro.inputs.empty()) {
        if (notify) {
            std::string message = result.message.empty()
                ? "The selected file does not contain a playable macro."
                : "Unable to load macro (ID " + std::to_string(result.errorId) + "):\n" + result.message;
            showLoadError(message);
        }
        return false;
    }

    auto& g = Global::get();
    g.macro = std::move(nextMacro);
    g.currentAction = 0;
    g.currentFrameFix = 0;
    g.restart = true;
    g.macro.canChangeFPS = false;
    g.macro.DllBotMacro = isNativeMacro(g.macro.botInfo.name, g.macro.botInfo.version);

    // If a macro is already playing, stop it first. The next toggle then
    // starts playback with the newly loaded macro.
    if (g.state == state::playing)
        Macro::togglePlaying();

    Macro::togglePlaying();
    Mod::get()->setSavedValue<int>(kActiveSlotKey, slot);

    if (notify) {
        Notification::create(
            slot == 0 ? "Loaded Slot 1 — Playback Started" : "Loaded Slot 2 — Playback Started",
            NotificationIcon::Success
        )->show();
    }
    return true;
}
