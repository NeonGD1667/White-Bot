#pragma once

#include "../includes.hpp"
#include "../utils/utils.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace wb::macro_save_ui {

enum class Format : int { Gdr, GdrJson, Gdr2, Slc2, Slc3, Wbr, Hydro, Oxy };
inline constexpr std::array<Format, 8> kFormats = {
    Format::Gdr, Format::GdrJson, Format::Gdr2, Format::Slc2,
    Format::Slc3, Format::Wbr, Format::Hydro, Format::Oxy
};

inline std::string name(Format f) {
    switch (f) {
        case Format::Gdr: return "GDR";
        case Format::GdrJson: return "GDR JSON";
        case Format::Gdr2: return "GDR2";
        case Format::Slc2: return "SLC2";
        case Format::Slc3: return "SLC3";
        case Format::Wbr: return "WBR";
        case Format::Hydro: return "Hydro";
        case Format::Oxy: return "Oxy";
    }
    return "WBR";
}
inline Format fromName(std::string const& s) {
    for (auto f : kFormats) if (name(f) == s) return f;
    return Format::Wbr;
}
inline Format defaultFormat() {
    return fromName(Mod::get()->getSettingValue<std::string>("default_macro_format"));
}
inline std::string join(std::vector<Format> const& values) {
    std::string out;
    for (auto f : values) { if (!out.empty()) out += "|"; out += name(f); }
    return out;
}
inline std::vector<Format> parse(std::string const& raw) {
    std::vector<Format> out;
    size_t start = 0;
    while (start < raw.size()) {
        auto end = raw.find('|', start);
        auto token = raw.substr(start, end == std::string::npos ? end : end - start);
        auto f = fromName(token);
        if (std::find(out.begin(), out.end(), f) == out.end()) out.push_back(f);
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return out;
}
inline std::vector<Format> priority() {
    auto values = parse(Mod::get()->getSavedValue<std::string>("macro_save_format_priority"));
    for (auto f : kFormats)
        if (std::find(values.begin(), values.end(), f) == values.end()) values.push_back(f);
    return values;
}
inline std::vector<Format> selected() {
    auto raw = Mod::get()->getSavedValue<std::string>("macro_save_selected_formats");
    if (raw.empty()) return { defaultFormat() };
    if (raw == "-") return {};
    return parse(raw);
}
inline void saveSelected(std::vector<Format> const& values) {
    // "-" represents an intentionally empty selection; an unset value means use the default format.
    Mod::get()->setSavedValue("macro_save_selected_formats", values.empty() ? "-" : join(values));
}
inline int save(Format f, std::string const& author, std::string const& desc, std::string const& path) {
    switch (f) {
        case Format::Gdr: return Macro::save(author, desc, path, false);
        case Format::GdrJson: return Macro::save(author, desc, path, true);
        case Format::Gdr2: return Macro::saveGDR2(author, desc, path);
        case Format::Slc2: return Macro::saveSLC2(author, desc, path);
        case Format::Slc3: return Macro::saveSLC3(author, desc, path);
        case Format::Wbr: return Macro::saveWBR(author, desc, path);
        case Format::Hydro: return Macro::saveHydro(author, desc, path);
        case Format::Oxy: return Macro::saveOxy(author, desc, path);
    }
    return 22;
}
inline std::string errorDetail(int result) {
    switch (result) {
        case 20: return "\n<cy>The file could not be created.</c>";
        case 21: return "\n<cy>Writing the file failed.</c>";
        case 22: return "\n<cy>This format could not store the macro (see the Geode log).</c>";
        case 30: return "\n<cy>The macro name cannot be used as a file path.</c>";
        case 31: return "\n<cy>The macro has no actions to save.</c>";
        case 40: return "\n<cy>The macro could not be converted to SLC.</c>";
        default: return "";
    }
}
} // namespace wb::macro_save_ui

class SaveMacroLayer;

class MacroFormatPickerLayer : public geode::Popup {
    SaveMacroLayer* m_parent = nullptr;
    std::vector<CCMenuItemToggler*> m_toggles;

    bool setup() {
        setTitle("Select Formats");
        auto menu = CCMenu::create();
        m_mainLayer->addChild(menu);
        auto current = wb::macro_save_ui::selected();
        for (size_t i = 0; i < wb::macro_save_ui::kFormats.size(); ++i) {
            auto f = wb::macro_save_ui::kFormats[i];
            auto label = CCLabelBMFont::create(wb::macro_save_ui::name(f).c_str(), "bigFont.fnt");
            label->setScale(0.48f);
            auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            auto toggle = CCMenuItemToggler::create(off, on, this, menu_selector(MacroFormatPickerLayer::onToggle));
            toggle->setTag(static_cast<int>(f));
            toggle->toggle(std::find(current.begin(), current.end(), f) != current.end());
            toggle->setPosition({-68.f + (i % 2) * 136.f, 76.f - (i / 2) * 38.f});
            menu->addChild(toggle);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({toggle->getPositionX() + 15.f, toggle->getPositionY()});
            menu->addChild(label);
            m_toggles.push_back(toggle);
        }
        auto apply = CCMenuItemSpriteExtra::create(ButtonSprite::create("Apply"), this, menu_selector(MacroFormatPickerLayer::onApply));
        apply->setPosition({0, -91});
        menu->addChild(apply);
        return true;
    }
public:
    static MacroFormatPickerLayer* create(SaveMacroLayer* parent) {
        auto ret = new MacroFormatPickerLayer();
        ret->m_parent = parent;
        if (ret->init(250, 250, Utils::getTexture().c_str())) {
            ret->setup();
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
    void onToggle(CCObject*) {}
    void onApply(CCObject*);
};

class MacroFormatSettingsLayer : public geode::Popup {
    std::vector<wb::macro_save_ui::Format> m_priority;
    std::vector<CCLabelBMFont*> m_labels;
    int m_selectedRow = 0;
    ButtonSprite* m_defaultSprite = nullptr;

    void refreshRows() {
        for (size_t i = 0; i < m_labels.size(); ++i) {
            auto text = std::to_string(i + 1) + ". " + wb::macro_save_ui::name(m_priority[i]);
            m_labels[i]->setString(text.c_str());
            m_labels[i]->setColor(i == static_cast<size_t>(m_selectedRow) ? ccYELLOW : ccWHITE);
        }
    }
    bool setup() {
        setTitle("Save Format Settings");
        auto menu = CCMenu::create();
        m_mainLayer->addChild(menu);

        auto defaultText = CCLabelBMFont::create("Default Format", "bigFont.fnt");
        defaultText->setScale(0.55f);
        defaultText->setPosition({-75, 77});
        menu->addChild(defaultText);

        m_defaultSprite = ButtonSprite::create(wb::macro_save_ui::name(wb::macro_save_ui::defaultFormat()).c_str(), 90, true, "bigFont.fnt", "GJ_button_04.png", 0, 0.55f);
        auto defaultButton = CCMenuItemSpriteExtra::create(
            m_defaultSprite, this, menu_selector(MacroFormatSettingsLayer::onNextDefault));
        defaultButton->setPosition({65, 77});
        menu->addChild(defaultButton);

        auto priorityTitle = CCLabelBMFont::create("Format Priority (select a row)", "bigFont.fnt");
        priorityTitle->setScale(0.48f);
        priorityTitle->setPosition({0, 43});
        menu->addChild(priorityTitle);

        m_priority = wb::macro_save_ui::priority();
        for (size_t i = 0; i < m_priority.size(); ++i) {
            auto label = CCLabelBMFont::create("", "chatFont.fnt");
            label->setAnchorPoint({0.f, 0.5f});
            label->setScale(0.62f);
            label->setPosition({-94, 18.f - static_cast<float>(i) * 19.f});
            label->setTag(static_cast<int>(i));
            menu->addChild(label);
            m_labels.push_back(label);
            auto row = CCMenuItemSpriteExtra::create(ButtonSprite::create("Select", 45, true, "goldFont.fnt", "GJ_button_04.png", 0, 0.4f),
                this, menu_selector(MacroFormatSettingsLayer::onSelectRow));
            row->setTag(static_cast<int>(i));
            row->setPosition({80, 18.f - static_cast<float>(i) * 19.f});
            menu->addChild(row);
        }

        auto up = CCMenuItemSpriteExtra::create(ButtonSprite::create("Up", 45, true, "goldFont.fnt", "GJ_button_04.png", 0, 0.45f), this, menu_selector(MacroFormatSettingsLayer::onMoveUp));
        up->setPosition({-48, -91}); menu->addChild(up);
        auto down = CCMenuItemSpriteExtra::create(ButtonSprite::create("Down", 45, true, "goldFont.fnt", "GJ_button_04.png", 0, 0.45f), this, menu_selector(MacroFormatSettingsLayer::onMoveDown));
        down->setPosition({10, -91}); menu->addChild(down);
        auto save = CCMenuItemSpriteExtra::create(ButtonSprite::create("Save"), this, menu_selector(MacroFormatSettingsLayer::onSave));
        save->setPosition({75, -91}); menu->addChild(save);

        refreshRows();
        return true;
    }
public:
    STATIC_CREATE(MacroFormatSettingsLayer, 270, 260)
    void onNextDefault(CCObject*) {
        auto all = wb::macro_save_ui::kFormats;
        auto current = wb::macro_save_ui::defaultFormat();
        auto it = std::find(all.begin(), all.end(), current);
        auto next = it == all.end() || ++it == all.end() ? all.front() : *it;
        Mod::get()->setSettingValue<std::string>("default_macro_format", wb::macro_save_ui::name(next));
        if (m_defaultSprite) m_defaultSprite->setString(wb::macro_save_ui::name(next).c_str());
    }
    void onSelectRow(CCObject* obj) { m_selectedRow = std::clamp(static_cast<int>(obj->getTag()), 0, 7); refreshRows(); }
    void onMoveUp(CCObject*) {
        if (m_selectedRow <= 0) return;
        std::swap(m_priority[m_selectedRow], m_priority[m_selectedRow - 1]);
        --m_selectedRow; refreshRows();
    }
    void onMoveDown(CCObject*) {
        if (m_selectedRow >= 7) return;
        std::swap(m_priority[m_selectedRow], m_priority[m_selectedRow + 1]);
        ++m_selectedRow; refreshRows();
    }
    void onSave(CCObject*) {
        Mod::get()->setSavedValue("macro_save_format_priority", wb::macro_save_ui::join(m_priority));
        keyBackClicked();
        Notification::create("Format settings saved", NotificationIcon::Success)->show();
    }
};

class SaveMacroLayer : public geode::Popup {
    TextInput* authorInput = nullptr;
    TextInput* descInput = nullptr;
    TextInput* nameInput = nullptr;
    CCLabelBMFont* formatSummary = nullptr;

    bool setup() {
        setTitle("Save Macro");
        cocos2d::CCPoint offset = (CCDirector::sharedDirector()->getWinSize() - m_mainLayer->getContentSize()) / 2;
        m_mainLayer->setPosition(m_mainLayer->getPosition() - offset);
        m_closeBtn->setPosition(m_closeBtn->getPosition() + offset);
        m_bgSprite->setPosition(m_bgSprite->getPosition() + offset);
        m_title->setPosition(m_title->getPosition() + offset);

        auto menu = CCMenu::create();
        m_mainLayer->addChild(menu);

        authorInput = TextInput::create(104, "Author", "chatFont.fnt");
        authorInput->setPosition({61, 42});
        authorInput->setString(GJAccountManager::sharedState()->m_username.c_str());
        menu->addChild(authorInput);

        auto optional = CCLabelBMFont::create("(optional)", "chatFont.fnt");
        optional->setPosition({61, 20}); optional->setOpacity(73); optional->setScale(0.575f);
        menu->addChild(optional);

        nameInput = TextInput::create(104, "Name", "chatFont.fnt");
        nameInput->setPosition({-61, 42});
        nameInput->setString(Global::get().macro.levelInfo.name);
        menu->addChild(nameInput);

        descInput = TextInput::create(226, "Description (optional)", "chatFont.fnt");
        descInput->setPositionY(-8);
        menu->addChild(descInput);

        auto save = CCMenuItemSpriteExtra::create(ButtonSprite::create("Save"), this, menu_selector(SaveMacroLayer::onSave));
        save->setPosition({0, -57}); menu->addChild(save);

        auto select = CCMenuItemSpriteExtra::create(ButtonSprite::create("Select Format", 105, true, "bigFont.fnt", "GJ_button_04.png", 0, 0.55f),
            this, menu_selector(SaveMacroLayer::onSelectFormats));
        select->setPosition({-64, -88}); menu->addChild(select);

        auto settings = CCMenuItemSpriteExtra::create(ButtonSprite::create("Save Format Settings", 125, true, "bigFont.fnt", "GJ_button_04.png", 0, 0.48f),
            this, menu_selector(SaveMacroLayer::onFormatSettings));
        settings->setPosition({65, -88}); menu->addChild(settings);

        formatSummary = CCLabelBMFont::create("", "chatFont.fnt");
        formatSummary->setScale(0.48f);
        formatSummary->setPosition({0, -111});
        menu->addChild(formatSummary);
        updateFormatSummary();
        return true;
    }

    void updateFormatSummary() {
        if (!formatSummary) return;
        auto chosen = wb::macro_save_ui::selected();
        std::string text = "Selected: ";
        if (chosen.empty()) text += "none";
        for (size_t i = 0; i < chosen.size(); ++i) {
            if (i) text += ", ";
            text += wb::macro_save_ui::name(chosen[i]);
        }
        formatSummary->setString(text.c_str());
    }

public:
    STATIC_CREATE(SaveMacroLayer, 285, 220)

    static void open() {
        if (Global::get().macro.inputs.empty()) {
            FLAlertLayer::create("Save Macro", "You can't save an <cl>empty</c> macro.", "Ok")->show();
            return;
        }
        asp::fs::Path folder = Mod::get()->getSettingValue<asp::fs::Path>("macros_folder");
        if (!asp::fs::exists(folder) && !utils::file::createDirectoryAll(folder).isOk()) {
            FLAlertLayer::create("Error", ("There was an error getting the folder \"" + folder.string() + "\". ID: 10").c_str(), "Ok")->show();
            return;
        }
        auto layer = create();
        if (!layer) return;
        layer->m_noElasticity = true;
        layer->show();
        auto sec = macroDurationSec();
        if (sec >= kLongMacroSec)
            Notification::create("Hydro is recommended for macros 4+ minutes long", NotificationIcon::Info)->show();
    }

    static double macroDurationSec() {
        auto& g = Global::get();
        float fps = g.macro.framerate > 1.f ? g.macro.framerate : 240.f;
        int last = 0;
        if (!g.macro.inputs.empty()) last = g.macro.inputs.back().frame;
        else if (g.macro.lastRecordedFrame > 0) last = g.macro.lastRecordedFrame;
        return static_cast<double>(last) / static_cast<double>(fps);
    }
    static constexpr double kLongMacroSec = 240.0;

    void onSelectFormats(CCObject*) {
        auto popup = MacroFormatPickerLayer::create(this);
        if (popup) popup->show();
    }
    void onFormatSettings(CCObject*) {
        auto popup = MacroFormatSettingsLayer::create();
        if (popup) popup->show();
    }
    void refreshFormatSummary() { updateFormatSummary(); }

    void onSave(CCObject*) {
        auto chosen = wb::macro_save_ui::selected();
        if (chosen.empty()) {
            FLAlertLayer::create("Save Macro", "Select at least one format before saving.", "Ok")->show();
            return;
        }
        std::string macroName = nameInput->getString();
        if (macroName.empty()) {
            FLAlertLayer::create("Save Macro", "Give a <cl>name</c> to the macro.", "Ok")->show();
            return;
        }
        auto path = Mod::get()->getSettingValue<asp::fs::Path>("macros_folder") / macroName;
        auto author = authorInput->getString();
        auto desc = descInput->getString();

        auto order = wb::macro_save_ui::priority();
        std::vector<std::string> failures;
        for (auto f : order) {
            if (std::find(chosen.begin(), chosen.end(), f) == chosen.end()) continue;
            int result = wb::macro_save_ui::save(f, author, desc, path.string());
            if (result != 0)
                failures.push_back(wb::macro_save_ui::name(f) + " (ID " + std::to_string(result) + ")" + wb::macro_save_ui::errorDetail(result));
        }
        if (!failures.empty()) {
            std::string message = "Some formats could not be saved:\n";
            for (auto const& failure : failures) message += "\n" + failure + "\n";
            FLAlertLayer::create("Save Macro", message.c_str(), "Ok")->show();
            return;
        }
        keyBackClicked();
        Notification::create(chosen.size() == 1 ? "Macro Saved" : fmt::format("Macro exported to {} formats", chosen.size()).c_str(), NotificationIcon::Success)->show();
    }
};

inline void MacroFormatPickerLayer::onToggle(CCObject* obj) {
    auto toggle = static_cast<CCMenuItemToggler*>(obj);
    auto chosen = wb::macro_save_ui::selected();
    auto f = static_cast<wb::macro_save_ui::Format>(toggle->getTag());
    bool wasSelected = std::find(chosen.begin(), chosen.end(), f) != chosen.end();
    if (wasSelected) chosen.erase(std::remove(chosen.begin(), chosen.end(), f), chosen.end());
    else chosen.push_back(f);
    wb::macro_save_ui::saveSelected(chosen);
}
inline void MacroFormatPickerLayer::onApply(CCObject*) {
    if (wb::macro_save_ui::selected().empty()) {
        FLAlertLayer::create("Select Formats", "Choose at least one format.", "Ok")->show();
        return;
    }
    if (m_parent) m_parent->refreshFormatSummary();
    keyBackClicked();
}
