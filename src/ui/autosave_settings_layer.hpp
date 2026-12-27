#include "../includes.hpp"

class AutoSaveLayer : public geode::Popup {

private:

	TextInput* intervalInput = nullptr;
	CCMenuItemToggler* intervalToggle = nullptr;
	CCMenuItemToggler* levelEndToggle = nullptr;
	CCMenuItemToggler* checkpointToggle = nullptr;
	CCLabelBMFont* intervalLbl = nullptr;
	CCLabelBMFont* intervalLbl2 = nullptr;

	public:\n	STATIC_CREATE(AutoSaveLayer, 250, 190)\n	private:

	// Geode v6: TextInput no longer wraps a CCTextInputNode, so the old
	// TextInputDelegate::textChanged override is replaced by a per-input
	// setCallback lambda (registered in setup()).
	void textChanged() {
		std::string str = intervalInput->getString();
		float mins = geode::utils::numFromString<float>(str).unwrapOr(0.f);

		Global::get().autosaveInterval = static_cast<int>(mins * 60);
		Mod::get()->setSavedValue("autosave_interval", str);
	}
	
    bool setup() {
        setTitle("AutoSave");
		m_title->setScale(0.575f);
		m_title->setPositionY(171);

		CCLabelBMFont* lbl = CCLabelBMFont::create("Per Interval", "bigFont.fnt");
		lbl->setPosition({56, 130});
		lbl->setAnchorPoint({0, 0.5f});
		lbl->setScale(0.32f);
		m_mainLayer->addChild(lbl);

		lbl = CCLabelBMFont::create("Per Checkpoint", "bigFont.fnt");
		lbl->setPosition({56, 94});
		lbl->setAnchorPoint({0, 0.5f});
		lbl->setScale(0.32f);
		m_mainLayer->addChild(lbl);

		lbl = CCLabelBMFont::create("On Level End", "bigFont.fnt");
		lbl->setPosition({56, 57});
		lbl->setAnchorPoint({0, 0.5f});
		lbl->setScale(0.32f);
		m_mainLayer->addChild(lbl);
		
		intervalLbl = CCLabelBMFont::create("Interval", "bigFont.fnt");
		intervalLbl->setPosition({169, 150});
		intervalLbl->setScale(0.325f);
		intervalLbl->setOpacity(94);
		m_mainLayer->addChild(intervalLbl);

		intervalLbl2 = CCLabelBMFont::create("mins", "bigFont.fnt");
		intervalLbl2->setPosition({188, 130});
		intervalLbl2->setAnchorPoint({0, 0.5f});
		intervalLbl2->setScale(0.22f);
		m_mainLayer->addChild(intervalLbl2);

		intervalInput = TextInput::create(50, "0", "bigFont.fnt");
		intervalInput->setPosition({169, 130});
		intervalInput->setScale(0.675f);
		intervalInput->setString(Mod::get()->getSavedValue<std::string>("autosave_interval").c_str());
		intervalInput->setCallback([this](std::string const&) { textChanged(); });
		intervalInput->setFilter("0123456789.");
		intervalInput->setMaxCharCount(4);
		m_mainLayer->addChild(intervalInput);

		intervalToggle = CCMenuItemToggler::create(
			CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
			CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
			this,
			menu_selector(AutoSaveLayer::onToggle)
		);
		intervalToggle->setPosition({35, 130});
		intervalToggle->setScale(0.6f);
		intervalToggle->toggle(Mod::get()->getSavedValue<bool>("autosave_interval_enabled"));
		m_buttonMenu->addChild(intervalToggle);

		checkpointToggle = CCMenuItemToggler::create(
			CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
			CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
			this,
			menu_selector(AutoSaveLayer::onToggle)
		);
		checkpointToggle->setPosition({35, 94});
		checkpointToggle->setScale(0.6f);
		checkpointToggle->toggle(Mod::get()->getSavedValue<bool>("autosave_checkpoint_enabled"));
		m_buttonMenu->addChild(checkpointToggle);

		levelEndToggle = CCMenuItemToggler::create(
			CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
			CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
			this,
			menu_selector(AutoSaveLayer::onToggle)
		);
		levelEndToggle->setPosition({35, 57});
		levelEndToggle->setScale(0.6f);
		levelEndToggle->toggle(Mod::get()->getSavedValue<bool>("autosave_levelend_enabled"));
		m_buttonMenu->addChild(levelEndToggle);

		ButtonSprite* btnSpr = ButtonSprite::create("Ok");
		btnSpr->setScale(0.7f);
		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(AutoSaveLayer::onClose));
		btn->setPosition({m_size.width / 2, 24});
		m_buttonMenu->addChild(btn);

		textChanged();
		updateInputs();

		return true;
    }

	void onToggle(CCObject*) {
		Loader::get()->queueInMainThread([this] {
			auto& g = Global::get();
			g.autosaveIntervalEnabled = intervalToggle->isToggled();
			g.mod->setSavedValue("autosave_interval_enabled", g.autosaveIntervalEnabled);
			g.mod->setSavedValue("autosave_checkpoint_enabled", checkpointToggle->isToggled());
			g.mod->setSavedValue("autosave_levelend_enabled", levelEndToggle->isToggled());
			updateInputs();
		});
	}

	void updateInputs() {
		auto& g = Global::get();

		intervalLbl->setOpacity(g.autosaveIntervalEnabled ? 255 : 100);
		intervalLbl2->setOpacity(g.autosaveIntervalEnabled ? 255 : 100);
		intervalInput->getBGSprite()->setOpacity(g.autosaveIntervalEnabled ? 90 : 30);
		intervalInput->setEnabled(g.autosaveIntervalEnabled);
		// v6 TextInput owns its placeholder and caret internally; unfocus()
		// detaches the IME and hides the caret.
		if (!g.autosaveIntervalEnabled) {
			intervalInput->unfocus();
		}

	}

public:
	
	void open(CCObject*) {
		create()->show();
	}

};