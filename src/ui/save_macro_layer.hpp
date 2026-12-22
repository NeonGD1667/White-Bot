#pragma once

#include "../includes.hpp"
#include "../utils/utils.hpp"

class SaveMacroLayer : public geode::Popup {
    TextInput* authorInput = nullptr;
    TextInput* descInput = nullptr;
    TextInput* nameInput = nullptr;

    enum class Format {
        Gdr,
        GdrJson,
        Gdr2,
        Slc2,
        Slc3,
        Wbr,
        Hydro,
        Oxy
    };

    // Starts on the format chosen in the "Default Macro Format" setting (mod.json).
    Format currentFormat = defaultFormat();

    CCMenuItemSpriteExtra* formatBtn = nullptr;

private:
    // Maps the "default_macro_format" setting to a format. The setting only offers values the menu can save; anything
    // else (for example a value stored by an older version) falls back to WBR, the default.
    static Format defaultFormat() {
        auto const value =
            Mod::get()->getSettingValue<std::string>("default_macro_format");

        if (value == "GDR")
            return Format::Gdr;

        if (value == "GDR JSON")
            return Format::GdrJson;

        if (value == "GDR2")
            return Format::Gdr2;

        if (value == "SLC2")
            return Format::Slc2;

        if (value == "SLC3")
            return Format::Slc3;

        if (value == "Hydro" || value == "HYDRO")
            return Format::Hydro;

        if (value == "Oxy" || value == "OXY")
            return Format::Oxy;

        return Format::Wbr;
    }

    // Name of the default format exactly as the setting spells it (see "one-of" in mod.json).
    static std::string defaultFormatName() {
        switch (defaultFormat()) {
            case Format::Gdr:
                return "GDR";

            case Format::GdrJson:
                return "GDR JSON";

            case Format::Gdr2:
                return "GDR2";

            case Format::Slc2:
                return "SLC2";

            case Format::Slc3:
                return "SLC3";

            case Format::Wbr:
                break;
            case Format::Hydro:
                return "Hydro";
            case Format::Oxy:
                return "Oxy";
        }

        return "WBR";
    }

    // Short reason appended to the generic error text (the "ID: n" part is unchanged).
    static std::string saveErrorDetail(int result) {
        switch (result) {
            case 20:
                return "\n<cy>The file could not be created.</c>";

            case 21:
                return "\n<cy>Writing the file failed.</c>";

            case 22:
                return "\n<cy>This format could not store the macro (see the "
                       "Geode log).</c>";

            case 30:
                return "\n<cy>The macro name cannot be used as a file path.</c>";

            case 31:
                return "\n<cy>The macro has no actions to save.</c>";

            case 40:
                return "\n<cy>The macro could not be converted to SLC.</c>";

            default:
                return "";
        }
    }

    std::string formatLabel() const {
        switch (currentFormat) {
            case Format::Gdr:
                return "Format: GDR";

            case Format::GdrJson:
                return "Format: JSON";

            case Format::Gdr2:
                return "Format: GDR2";

            case Format::Slc2:
                return "Format: SLC2";

            case Format::Slc3:
                return "Format: SLC3";

            case Format::Wbr:
                return "Format: WBR";

            case Format::Hydro:
                return "Format: Hydro";

            case Format::Oxy:
                return "Format: Oxy";
        }

        return "Format: GDR";
    }

    void updateFormatButton() {
        if (!formatBtn)
            return;

        if (auto* children = formatBtn->getChildren()) {
            if (children->count() > 0) {
                if (auto* bs = typeinfo_cast<ButtonSprite*>(
                        children->objectAtIndex(0)
                    )) {
                    bs->setString(formatLabel().c_str());
                }
            }
        }
    }

    bool setup() {
        setTitle("Save Macro");

        cocos2d::CCPoint offset =
            (CCDirector::sharedDirector()->getWinSize() -
             m_mainLayer->getContentSize()) / 2;

        m_mainLayer->setPosition(
            m_mainLayer->getPosition() - offset
        );

        m_closeBtn->setPosition(
            m_closeBtn->getPosition() + offset
        );

        m_bgSprite->setPosition(
            m_bgSprite->getPosition() + offset
        );

        m_title->setPosition(
            m_title->getPosition() + offset
        );

        CCMenu* menu = CCMenu::create();
        m_mainLayer->addChild(menu);

        // Author
        authorInput = TextInput::create(
            104,
            "Author",
            "chatFont.fnt"
        );

        authorInput->setPosition({61, 42});

        authorInput->setString(
            GJAccountManager::sharedState()->m_username.c_str()
        );

        menu->addChild(authorInput);

        CCLabelBMFont* optionalLabel =
            CCLabelBMFont::create(
                "(optional)",
                "chatFont.fnt"
            );

        optionalLabel->setPosition({61, 20});
        optionalLabel->setOpacity(73);
        optionalLabel->setScale(0.575f);

        menu->addChild(optionalLabel);

        // Name
        nameInput = TextInput::create(
            104,
            "Name",
            "chatFont.fnt"
        );

        nameInput->setPosition({-61, 42});

        nameInput->setString(
            Global::get().macro.levelInfo.name
        );

        menu->addChild(nameInput);

        // Description
        descInput = TextInput::create(
            226,
            "Description (optional)",
            "chatFont.fnt"
        );

        descInput->setPositionY(-8);

        menu->addChild(descInput);

        // Save button
        ButtonSprite* saveSpr =
            ButtonSprite::create("Save");

        saveSpr->setScale(0.725f);

        CCMenuItemSpriteExtra* saveBtn =
            CCMenuItemSpriteExtra::create(
                saveSpr,
                this,
                menu_selector(SaveMacroLayer::onSave)
            );

        saveBtn->setPositionY(-56);

        menu->addChild(saveBtn);

        // Format button
        ButtonSprite* formatSpr =
            ButtonSprite::create(
                formatLabel().c_str(),
                90,
                true,
                "bigFont.fnt",
                "GJ_button_04.png",
                0,
                0.6f
            );

        formatSpr->setScale(0.6f);

        formatBtn =
            CCMenuItemSpriteExtra::create(
                formatSpr,
                this,
                menu_selector(SaveMacroLayer::onCycleFormat)
            );

        formatBtn->setPosition({
            -83,
            -78
        });

        menu->addChild(formatBtn);

        // Small hint next to the format button: the format set in "Default Macro Format" (mod.json)
        CCLabelBMFont* defaultLabel =
            CCLabelBMFont::create(
                (
                    "Default: " +
                    defaultFormatName()
                ).c_str(),
                "chatFont.fnt"
            );

        defaultLabel->setAnchorPoint({0.f, 0.5f});
        defaultLabel->setPosition({-50, -78});
        defaultLabel->setOpacity(110);
        defaultLabel->setScale(0.5f);

        menu->addChild(defaultLabel);

        return true;
    }

public:
    STATIC_CREATE(SaveMacroLayer, 285, 194)

    static void open() {
        if (Global::get().macro.inputs.empty()) {
            return FLAlertLayer::create(
                "Save Macro",
                "You can't save an <cl>empty</c> macro.",
                "Ok"
            )->show();
        }

        asp::fs::Path path =
            Mod::get()->getSettingValue<
                asp::fs::Path
            >("macros_folder");

        if (!asp::fs::exists(path)) {
            if (!utils::file::createDirectoryAll(path).isOk()) {
                return FLAlertLayer::create(
                    "Error",
                    (
                        "There was an error getting the folder \"" +
                        path.string() +
                        "\". ID: 10"
                    ).c_str(),
                    "Ok"
                )->show();
            }
        }

        SaveMacroLayer* layerReal = create();
        layerReal->m_noElasticity = true;
        layerReal->show();
        // After menu is up: recommend Hydro for 4+ minute macros
        layerReal->maybeShowHydroTip();
    }

    void onCycleFormat(CCObject*) {
        switch (currentFormat) {
            case Format::Gdr:
                currentFormat = Format::GdrJson;
                break;

            case Format::GdrJson:
                currentFormat = Format::Gdr2;
                break;

            case Format::Gdr2:
                currentFormat = Format::Slc2;
                break;

            case Format::Slc2:
                currentFormat = Format::Slc3;
                break;

            case Format::Slc3:
                currentFormat = Format::Wbr;
                break;

            case Format::Wbr:
                currentFormat = Format::Hydro;
                break;

            case Format::Hydro:
                currentFormat = Format::Oxy;
                break;

            case Format::Oxy:
                currentFormat = Format::Gdr;
                break;
        }

        updateFormatButton();
    }


    // Estimated duration in seconds from frames / framerate
    static double macroDurationSec() {
        auto& g = Global::get();
        float fps = g.macro.framerate > 1.f ? g.macro.framerate : 240.f;
        int last = 0;
        if (!g.macro.inputs.empty())
            last = g.macro.inputs.back().frame;
        else if (g.macro.lastRecordedFrame > 0)
            last = g.macro.lastRecordedFrame;
        return static_cast<double>(last) / static_cast<double>(fps);
    }

    static constexpr double kLongMacroSec = 4.0 * 60.0; // 4 minutes

    void maybeShowHydroTip() {
        double sec = macroDurationSec();
        if (sec < kLongMacroSec)
            return;

        // Prefer Hydro for long macros
        if (currentFormat != Format::Hydro) {
            currentFormat = Format::Hydro;
            updateFormatButton();
        }

        int mins = static_cast<int>(sec / 60.0);
        int secs = static_cast<int>(sec) % 60;
        FLAlertLayer::create(
            "Long Macro",
            fmt::format(
                "This macro is about <cl>{}m {}s</c> long.\n\n"
                "<cg>Hydro</c> is recommended for long levels (4+ minutes):\n"
                "smaller files and faster load than casual formats.\n\n"
                "Format has been set to <cy>Hydro</c> — change it if you prefer.",
                mins, secs
            ).c_str(),
            "Ok"
        )->show();
    }

    void onSave(CCObject*) {
        if (macroDurationSec() >= kLongMacroSec &&
            currentFormat != Format::Hydro) {
            // Non-blocking tip; user already chose another format
            Notification::create(
                "Tip: Hydro is better for 4+ min macros",
                NotificationIcon::Info
            )->show();
        }

        std::string macroName =
            nameInput->getString();

        if (macroName.empty()) {
            return FLAlertLayer::create(
                "Save Macro",
                "Give a <cl>name</c> to the macro.",
                "Ok"
            )->show();
        }

        asp::fs::Path path =
            Mod::get()->getSettingValue<
                asp::fs::Path
            >("macros_folder") /
            macroName;

        std::string author =
            authorInput->getString();

        std::string desc =
            descInput->getString();

        int result = 0;

        switch (currentFormat) {
            case Format::Gdr:
                result = Macro::save(
                    author,
                    desc,
                    path.string(),
                    false
                );
                break;

            case Format::GdrJson:
                result = Macro::save(
                    author,
                    desc,
                    path.string(),
                    true
                );
                break;

            case Format::Gdr2:
                result = Macro::saveGDR2(
                    author,
                    desc,
                    path.string()
                );
                break;

            case Format::Slc2:
                result = Macro::saveSLC2(
                    author,
                    desc,
                    path.string()
                );
                break;

            case Format::Slc3:
                result = Macro::saveSLC3(
                    author,
                    desc,
                    path.string()
                );
                break;

            case Format::Wbr:
                result = Macro::saveWBR(
                    author,
                    desc,
                    path.string()
                );
                break;

            case Format::Hydro:
                result = Macro::saveHydro(
                    author,
                    desc,
                    path.string()
                );
                break;

            case Format::Oxy:
                result = Macro::saveOxy(
                    author,
                    desc,
                    path.string()
                );
                break;
        }

        if (result != 0) {
            return FLAlertLayer::create(
                "Error",
                (
                    "There was an error saving the macro. ID: " +
                    std::to_string(result) +
                    saveErrorDetail(result)
                ).c_str(),
                "Ok"
            )->show();
        }

        this->keyBackClicked();

        Notification::create(
            "Macro Saved",
            NotificationIcon::Success
        )->show();
    }
};
