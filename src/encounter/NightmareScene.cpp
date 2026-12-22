#include "NightmareScene.hpp"

using namespace geode::prelude;

namespace {
const char* stageName(nightmare::EncounterStage stage) {
    using nightmare::EncounterStage;
    switch (stage) {
        case EncounterStage::Signal: return "THE SIGNAL";
        case EncounterStage::FirstContact: return "FIRST CONTACT";
        case EncounterStage::Collapse: return "COLLAPSE";
        case EncounterStage::Corruption: return "CORRUPTION";
        case EncounterStage::Hunt: return "THE HUNT";
        case EncounterStage::Afterimage: return "AFTERIMAGE";
        case EncounterStage::Finished: return "SILENCE";
    }
    return "";
}
}

cocos2d::CCScene* NightmareScene::createScene() {
    auto scene = CCScene::create();
    auto layer = new NightmareScene();

    if (!scene || !layer || !layer->init()) {
        CC_SAFE_DELETE(layer);
        return nullptr;
    }

    layer->autorelease();
    scene->addChild(layer);
    return scene;
}

bool NightmareScene::init() {
    if (!CCLayerColor::initWithColor(ccc4(5, 3, 12, 255))) {
        return false;
    }

    auto win = CCDirector::sharedDirector()->getWinSize();

    auto title = CCLabelBMFont::create("NIGHTMARE ENGINE", "bigFont.fnt");
    if (title) {
        title->setScale(0.75f);
        title->setColor({190, 185, 205});
        title->setPosition({win.width / 2.0f, win.height * 0.82f});
        this->addChild(title);
    }

    m_stageLabel = CCLabelBMFont::create("THE SIGNAL", "bigFont.fnt");
    if (m_stageLabel) {
        m_stageLabel->setScale(0.9f);
        m_stageLabel->setColor({190, 35, 55});
        m_stageLabel->setPosition({win.width / 2.0f, win.height * 0.63f});
        this->addChild(m_stageLabel);
    }

    // A silent, deliberately incomplete silhouette mark. It never displays dialogue.
    m_entityMark = CCLabelBMFont::create("?", "bigFont.fnt");
    if (m_entityMark) {
        m_entityMark->setScale(2.4f);
        m_entityMark->setOpacity(0);
        m_entityMark->setColor({125, 15, 35});
        m_entityMark->setPosition({win.width / 2.0f, win.height * 0.43f});
        this->addChild(m_entityMark);
    }

    auto warning = CCLabelBMFont::create(
        "DO NOT LOOK AWAY",
        "bigFont.fnt"
    );
    if (warning) {
        warning->setScale(0.42f);
        warning->setColor({95, 85, 105});
        warning->setPosition({win.width / 2.0f, win.height * 0.24f});
        this->addChild(warning);
    }

    auto returnButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("RETURN"),
        this,
        menu_selector(NightmareScene::onReturnToMenu)
    );
    auto menu = CCMenu::create();
    menu->addChild(returnButton);
    menu->setPosition({win.width / 2.0f, win.height * 0.10f});
    this->addChild(menu);

    m_controller.start(0x7E7E7u);
    this->scheduleUpdate();
    return true;
}

void NightmareScene::update(float deltaSeconds) {
    CCLayerColor::update(deltaSeconds);
    m_controller.update(deltaSeconds);
    m_visualClock += std::min(deltaSeconds, 0.1f);
    refreshStageText();

    if (m_entityMark) {
        const auto state = m_controller.snapshot();
        if (state.stage >= nightmare::EncounterStage::FirstContact &&
            state.stage <= nightmare::EncounterStage::Hunt) {
            const float pulse = 0.25f + 0.25f * std::sin(m_visualClock * 5.0f);
            m_entityMark->setOpacity(static_cast<GLubyte>(pulse * 255.0f));
            m_entityMark->setScale(2.1f + 0.2f * std::sin(m_visualClock * 3.0f));
        } else {
            m_entityMark->setOpacity(0);
        }
    }
}

void NightmareScene::refreshStageText() {
    if (!m_stageLabel) return;
    m_stageLabel->setString(stageName(m_controller.snapshot().stage));
}

void NightmareScene::onReturnToMenu(CCObject*) {
    this->unscheduleAllSelectors();
    this->stopAllActions();
    m_controller.reset();
    CCDirector::sharedDirector()->popScene();
}

void NightmareScene::onExit() {
    this->unscheduleAllSelectors();
    this->stopAllActions();
    m_controller.reset();
    CCLayerColor::onExit();
}
