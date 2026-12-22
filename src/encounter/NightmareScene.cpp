#include "NightmareScene.hpp"
#include "AncientWritingArchive.hpp"

#include <algorithm>
#include <cmath>
#include <string>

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

const char* laneName(int lane) {
    switch (lane) {
        case 0: return "LEFT";
        case 1: return "CENTER";
        default: return "RIGHT";
    }
}
}

cocos2d::CCScene* NightmareScene::createScene() {
    // The menu callback can fire more than once during a transition.
    // Never stack multiple copies of the custom arena.
    if (!nightmare::SceneLifecycle::tryOpen()) {
        return nullptr;
    }

    auto scene = CCScene::create();
    auto layer = new NightmareScene();

    if (!scene || !layer || !layer->init()) {
        CC_SAFE_DELETE(layer);
        nightmare::SceneLifecycle::markClosed();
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

    auto* director = CCDirector::sharedDirector();
    if (!director) {
        log::error("Nightmare Engine: director unavailable during arena initialization");
        return false;
    }
    auto win = director->getWinSize();

    auto title = CCLabelBMFont::create("NIGHTMARE ENGINE", "bigFont.fnt");
    if (title) {
        title->setScale(0.75f);
        title->setColor({190, 185, 205});
        title->setPosition({win.width / 2.0f, win.height * 0.88f});
        this->addChild(title);
    }

    m_stageLabel = CCLabelBMFont::create("THE SIGNAL", "bigFont.fnt");
    if (m_stageLabel) {
        m_stageLabel->setScale(0.9f);
        m_stageLabel->setColor({190, 35, 55});
        m_stageLabel->setPosition({win.width / 2.0f, win.height * 0.77f});
        this->addChild(m_stageLabel);
    }

    m_corruptionOverlay = CCLabelBMFont::create("///////", "bigFont.fnt");
    if (m_corruptionOverlay) {
        m_corruptionOverlay->setScale(0.7f);
        m_corruptionOverlay->setOpacity(0);
        m_corruptionOverlay->setColor({110, 15, 35});
        m_corruptionOverlay->setPosition({win.width / 2.0f, win.height * 0.68f});
        this->addChild(m_corruptionOverlay);
    }

    m_entityMark = CCLabelBMFont::create("///", "bigFont.fnt");
    if (m_entityMark) {
        m_entityMark->setScale(2.4f);
        m_entityMark->setOpacity(0);
        m_entityMark->setColor({125, 15, 35});
        m_entityMark->setPosition({win.width / 2.0f, win.height * 0.59f});
        this->addChild(m_entityMark);
    }

    m_warningLabel = CCLabelBMFont::create("MOVE. IT IS LISTENING.", "bigFont.fnt");
    if (m_warningLabel) {
        m_warningLabel->setScale(0.42f);
        m_warningLabel->setColor({150, 35, 50});
        m_warningLabel->setPosition({win.width / 2.0f, win.height * 0.49f});
        this->addChild(m_warningLabel);
    }

    m_playerMarker = CCLabelBMFont::create("O", "bigFont.fnt");
    if (m_playerMarker) {
        m_playerMarker->setScale(1.3f);
        m_playerMarker->setColor({100, 205, 220});
        this->addChild(m_playerMarker);
        positionPlayer();
    }

    m_resultLabel = CCLabelBMFont::create("DODGE THE RED WARNING", "bigFont.fnt");
    if (m_resultLabel) {
        m_resultLabel->setScale(0.36f);
        m_resultLabel->setColor({120, 110, 130});
        m_resultLabel->setPosition({win.width / 2.0f, win.height * 0.28f});
        this->addChild(m_resultLabel);
    }

    m_writingSelectionLabel = CCLabelBMFont::create("WRITING 1/63", "bigFont.fnt");
    if (m_writingSelectionLabel) {
        m_writingSelectionLabel->setScale(0.29f);
        m_writingSelectionLabel->setColor({175, 155, 190});
        m_writingSelectionLabel->setPosition({win.width / 2.0f, win.height * 0.385f});
        this->addChild(m_writingSelectionLabel);
    }

    m_notebookLabel = CCLabelBMFont::create("ANCIENT WRITINGS READ: 0/63", "bigFont.fnt");
    if (m_notebookLabel) {
        m_notebookLabel->setScale(0.32f);
        m_notebookLabel->setColor({135, 155, 165});
        m_notebookLabel->setPosition({win.width / 2.0f, win.height * 0.42f});
        this->addChild(m_notebookLabel);
    }

    m_stabilityLabel = CCLabelBMFont::create("SIGNAL STABILITY: ***", "bigFont.fnt");
    if (m_stabilityLabel) {
        m_stabilityLabel->setScale(0.36f);
        m_stabilityLabel->setColor({130, 115, 140});
        m_stabilityLabel->setPosition({win.width / 2.0f, win.height * 0.20f});
        this->addChild(m_stabilityLabel);
    }

    // Every clue is an ancient written account. No physical-object clues.
    auto evidenceMenu = CCMenu::create();
    auto previousSprite = ButtonSprite::create("< PREVIOUS");
    auto readSprite = ButtonSprite::create("READ WRITING");
    auto nextSprite = ButtonSprite::create("NEXT >");
    auto compareSprite = ButtonSprite::create("CONNECT STORY");
    if (!evidenceMenu || !previousSprite || !readSprite || !nextSprite || !compareSprite) return false;
    previousSprite->setScale(0.55f);
    readSprite->setScale(0.62f);
    nextSprite->setScale(0.55f);
    compareSprite->setScale(0.55f);
    auto previousButton = CCMenuItemSpriteExtra::create(previousSprite, this, menu_selector(NightmareScene::onPreviousWriting));
    auto readButton = CCMenuItemSpriteExtra::create(readSprite, this, menu_selector(NightmareScene::onReadWriting));
    auto nextButton = CCMenuItemSpriteExtra::create(nextSprite, this, menu_selector(NightmareScene::onNextWriting));
    auto compareButton = CCMenuItemSpriteExtra::create(compareSprite, this, menu_selector(NightmareScene::onConnectStory));
    if (!previousButton || !readButton || !nextButton || !compareButton) return false;
    previousButton->setPosition({-140.0f, 0.0f});
    readButton->setPosition({0.0f, 0.0f});
    nextButton->setPosition({140.0f, 0.0f});
    compareButton->setPosition({0.0f, -48.0f});
    evidenceMenu->addChild(previousButton);
    evidenceMenu->addChild(readButton);
    evidenceMenu->addChild(nextButton);
    evidenceMenu->addChild(compareButton);
    evidenceMenu->setPosition({win.width / 2.0f, win.height * 0.34f});
    this->addChild(evidenceMenu);
    refreshWritingSelection();

    // Treat essential controls as required UI: if any allocation fails,
    // abort scene initialization instead of leaving an unusable encounter.
    auto controls = CCMenu::create();
    auto leftSprite = ButtonSprite::create("LEFT");
    auto rightSprite = ButtonSprite::create("RIGHT");
    if (!controls || !leftSprite || !rightSprite) {
        return false;
    }

    auto left = CCMenuItemSpriteExtra::create(
        leftSprite, this, menu_selector(NightmareScene::onMoveLeft)
    );
    auto right = CCMenuItemSpriteExtra::create(
        rightSprite, this, menu_selector(NightmareScene::onMoveRight)
    );
    if (!left || !right) {
        return false;
    }

    left->setPosition({-65.0f, 0.0f});
    right->setPosition({65.0f, 0.0f});
    controls->addChild(left);
    controls->addChild(right);
    controls->setPosition({win.width / 2.0f, win.height * 0.085f});
    this->addChild(controls);

    auto returnSprite = ButtonSprite::create("RETURN");
    auto returnMenu = CCMenu::create();
    if (!returnSprite || !returnMenu) {
        return false;
    }

    auto returnButton = CCMenuItemSpriteExtra::create(
        returnSprite, this, menu_selector(NightmareScene::onReturnToMenu)
    );
    if (!returnButton) {
        return false;
    }

    returnMenu->addChild(returnButton);
    returnMenu->setPosition({win.width - 55.0f, win.height - 28.0f});
    this->addChild(returnMenu);

    m_controller.start(0x7E7E7u);
    this->scheduleUpdate();
    return true;
}

void NightmareScene::update(float deltaSeconds) {
    m_controller.update(deltaSeconds);
    if (std::isfinite(deltaSeconds) && deltaSeconds > 0.0f) {
        m_visualClock += std::min(deltaSeconds, 0.1f);
    }
    const auto state = m_controller.snapshot();
    refreshStageText();
    refreshAttackPresentation();

    if (state.attackActive) {
        this->setColor({42, 0, 12});
    } else if (state.stage >= nightmare::EncounterStage::Collapse &&
               std::sin(m_visualClock * 17.0f) > 0.88f) {
        this->setColor({28, 0, 20});
    } else {
        this->setColor({5, 3, 12});
    }

    if (m_corruptionOverlay) {
        if (state.stage >= nightmare::EncounterStage::Collapse &&
            state.stage <= nightmare::EncounterStage::Hunt) {
            const float flicker = 0.18f + 0.30f * std::abs(std::sin(m_visualClock * 13.0f));
            m_corruptionOverlay->setOpacity(static_cast<GLubyte>(flicker * 255.0f));
        } else {
            m_corruptionOverlay->setOpacity(0);
        }
    }

    if (m_entityMark) {
        if (state.stage >= nightmare::EncounterStage::FirstContact &&
            state.stage <= nightmare::EncounterStage::Hunt) {
            const float pulse = 0.25f + 0.25f * std::sin(m_visualClock * 5.0f);
            m_entityMark->setOpacity(static_cast<GLubyte>(pulse * 255.0f));
            m_entityMark->setScale(2.1f + 0.2f * std::sin(m_visualClock * 3.0f));
            const int teleportSlot = static_cast<int>(m_visualClock / 2.7f);
            if (teleportSlot != m_lastTeleportSlot) {
                m_lastTeleportSlot = teleportSlot;
                auto* director = CCDirector::sharedDirector();
                if (!director) {
                    m_entityMark->setOpacity(0);
                    return;
                }
                const auto win = director->getWinSize();
                const int lane = (teleportSlot * 7 + 1) % 3;
                const float heightOffset = (teleportSlot % 2 == 0) ? 0.0f : 0.07f;
                const float x = win.width * (0.25f + 0.25f * static_cast<float>(lane));
                const float y = win.height * (0.54f + heightOffset);
                m_entityMark->setPosition({x, y});
            }
        } else {
            m_entityMark->setOpacity(0);
        }
    }
}

void NightmareScene::refreshStageText() {
    if (m_stageLabel) {
        m_stageLabel->setString(stageName(m_controller.snapshot().stage));
    }
}

int NightmareScene::laneForAttack(std::uint32_t attackIndex) const {
    return static_cast<int>(((attackIndex * 2u) + 1u) % 3u);
}

void NightmareScene::refreshAttackPresentation() {
    const auto state = m_controller.snapshot();

    if (state.telegraphActive) {
        const int targetLane = laneForAttack(state.attackIndex + 1u);
        if (m_warningLabel) {
            m_warningLabel->setString(
                (std::string("WARNING: ") + laneName(targetLane)).c_str()
            );
            m_warningLabel->setColor({255, 35, 45});
        }
    } else if (state.attackActive) {
        const int targetLane = laneForAttack(state.attackIndex);
        if (m_warningLabel) {
            m_warningLabel->setString("GLITCH STRIKE");
            m_warningLabel->setColor({255, 15, 25});
        }

        if (state.attackIndex != m_lastResolvedAttack) {
            m_lastResolvedAttack = state.attackIndex;
            if (m_playerLane == targetLane) {
                --m_stability;
                if (m_resultLabel) m_resultLabel->setString("IT FOUND YOU.");
                if (m_stability <= 0) {
                    m_controller.start(0x7E7E7u);
                    resetEncounterPresentation();
                    if (m_resultLabel) m_resultLabel->setString("THE SIGNAL STARTS AGAIN.");
                }
                if (m_stabilityLabel) { const std::string stars(m_stability, static_cast<char>(42)); m_stabilityLabel->setString((std::string("SIGNAL STABILITY: ") + stars).c_str()); }
            } else {
                ++m_survivedAttacks;
                if (m_resultLabel) { const auto message = std::string("IT MISSED. FOR NOW. SURVIVED: ") + std::to_string(m_survivedAttacks); m_resultLabel->setString(message.c_str()); }
            }
        }
    } else {
        if (m_warningLabel) {
            m_warningLabel->setString("MOVE. IT IS LISTENING.");
            m_warningLabel->setColor({150, 35, 50});
        }
    }

    if (state.finished && m_resultLabel) {
        m_resultLabel->setString("IT DID NOT LEAVE.");
    }
}

void NightmareScene::resetEncounterPresentation() {
    m_playerLane = 1;
    m_stability = 3;
    m_lastResolvedAttack = 0;
    m_survivedAttacks = 0;
    m_lastTeleportSlot = -1;
    m_visualClock = 0.0f;

    if (m_stabilityLabel) {
        m_stabilityLabel->setString("SIGNAL STABILITY: ***");
    }
    if (m_warningLabel) {
        m_warningLabel->setString("MOVE. IT IS LISTENING.");
        m_warningLabel->setColor({150, 35, 50});
    }
    if (m_entityMark) {
        m_entityMark->setOpacity(0);
    }
    if (m_corruptionOverlay) {
        m_corruptionOverlay->setOpacity(0);
    }
    positionPlayer();
}

void NightmareScene::positionPlayer() {
    if (!m_playerMarker) return;
    auto* director = CCDirector::sharedDirector();
    if (!director) return;
    const auto win = director->getWinSize();
    const float x = win.width * (0.25f + 0.25f * static_cast<float>(m_playerLane));
    m_playerMarker->setPosition({x, win.height * 0.37f});
}

void NightmareScene::onMoveLeft(CCObject*) {
    m_playerLane = std::max(0, m_playerLane - 1);
    positionPlayer();
}

void NightmareScene::onMoveRight(CCObject*) {
    m_playerLane = std::min(2, m_playerLane + 1);
    positionPlayer();
}

void NightmareScene::refreshWritingSelection() {
    if (!m_writingSelectionLabel) return;
    const auto selected = static_cast<std::size_t>(m_selectedWriting);
    const auto index = selected + 1;
    const std::string title = selected < nightmare::ancientWritingTitles.size()
        ? nightmare::ancientWritingTitles[selected] : "UNTRANSLATED INSCRIPTION";
    const auto line = "WRITING " + std::to_string(index) + "/63 - " + title;
    m_writingSelectionLabel->setString(line.c_str());
}

void NightmareScene::onPreviousWriting(CCObject*) {
    m_selectedWriting = (m_selectedWriting + 62) % 63;
    refreshWritingSelection();
}

void NightmareScene::onNextWriting(CCObject*) {
    m_selectedWriting = (m_selectedWriting + 1) % 63;
    refreshWritingSelection();
}

void NightmareScene::onReadWriting(CCObject*) {
    const auto index = static_cast<std::size_t>(m_selectedWriting);
    if (index >= nightmare::ancientWritingTexts.size()) {
        if (m_resultLabel) m_resultLabel->setString("THIS ANCIENT INSCRIPTION HAS NOT BEEN TRANSLATED YET.");
        return;
    }
    const auto writing = static_cast<nightmare::AncientWriting>(m_selectedWriting);
    const bool firstRead = m_notebook.read(writing);
    if (firstRead) {
        const std::string heading = "ANCIENT WRITING " + std::to_string(index + 1);
        auto* writingPopup = FLAlertLayer::create(
            heading.c_str(),
            nightmare::ancientWritingTexts[index],
            "CLOSE"
        );
        if (writingPopup) {
            writingPopup->show();
        } else if (m_resultLabel) {
            m_resultLabel->setString("THE INSCRIPTION COULD NOT BE OPENED. YOUR DISCOVERY IS STILL RECORDED.");
        }
    } else if (m_resultLabel) {
        m_resultLabel->setString("YOU HAVE ALREADY READ THIS ANCIENT WRITING.");
    }
    if (m_notebookLabel) {
        const auto count = std::to_string(m_notebook.readCount());
        m_notebookLabel->setString(("ANCIENT WRITINGS READ: " + count + "/63").c_str());
    }
}

void NightmareScene::onConnectStory(CCObject*) {
    const bool formed = m_notebook.connectStory();
    if (m_resultLabel) {
        if (formed) {
            m_resultLabel->setString("THE FRAGMENTS FORM ONE ACCOUNT...\nBUT THE STORY IS STILL INCOMPLETE. WHO WERE THEY, AND WHY DID THEY COME?");
        } else if (m_notebook.readCount() < 63) {
            m_resultLabel->setString("THE ACCOUNT IS INCOMPLETE. FIND THE OTHER ANCIENT WRITINGS BEFORE CONNECTING THE STORY.");
        } else {
            m_resultLabel->setString("YOU HAVE ALREADY CONNECTED THESE FRAGMENTS. THE ACCOUNT STILL LEAVES QUESTIONS.");
        }
    }
    if (m_notebookLabel) {
        const auto count = std::to_string(m_notebook.readCount());
        const char* status = m_notebook.hasDeduction(nightmare::Deduction::ReconstructedAccount)
            ? "FRAGMENTS CONNECTED - STORY UNSOLVED" : "ACCOUNT INCOMPLETE";
        m_notebookLabel->setString((std::string("ANCIENT WRITINGS READ: ") + count + "/63 - " + status).c_str());
    }
}

void NightmareScene::onReturnToMenu(CCObject*) {
    if (!m_lifecycle.beginLeaving()) return;
    this->unscheduleAllSelectors();
    this->stopAllActions();
    m_controller.reset();
    m_notebook.reset();
    if (auto* director = CCDirector::sharedDirector()) {
        director->popScene();
    } else {
        m_lifecycle.cancelLeaving();
        log::error("Nightmare Engine: director unavailable while returning to menu");
    }
}

void NightmareScene::onExit() {
    this->unscheduleAllSelectors();
    this->stopAllActions();
    m_controller.reset();
    m_notebook.reset();
    nightmare::SceneLifecycle::markClosed();
    CCLayerColor::onExit();
}
