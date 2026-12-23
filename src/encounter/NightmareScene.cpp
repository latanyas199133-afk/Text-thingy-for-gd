#include "NightmareScene.hpp"
#include "AncientWritingArchive.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
void drawPolygon(cocos2d::CCDrawNode* node, std::initializer_list<cocos2d::CCPoint> vertices,
                 const cocos2d::ccColor4F& fill) {
    if (!node || vertices.size() < 3) return;
    std::vector<cocos2d::CCPoint> points(vertices);
    node->drawPolygon(points.data(), static_cast<unsigned int>(points.size()), fill, 0.0f, fill);
}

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

    // The Horror is an impossible corruption pattern: no head, torso, limbs,
    // face, or readable creature outline. It is a torn hole in the image.
    m_entityMark = CCDrawNode::create();
    if (m_entityMark) {
        const cocos2d::ccColor4F voidInk{0.002f, 0.001f, 0.008f, 1.0f};
        const cocos2d::ccColor4F redInk{0.82f, 0.015f, 0.075f, 0.96f};
        const cocos2d::ccColor4F cyanInk{0.10f, 0.82f, 0.92f, 0.88f};
        const cocos2d::ccColor4F whiteInk{0.88f, 0.82f, 0.91f, 0.82f};
        const cocos2d::ccColor4F violetInk{0.38f, 0.04f, 0.72f, 0.9f};
        // Disconnected, offset slabs create a broken signal rather than anatomy.
        drawPolygon(m_entityMark, {{-61, 38}, {-21, 42}, {-8, 34}, {-49, 29}}, redInk);
        drawPolygon(m_entityMark, {{12, 55}, {58, 49}, {43, 40}, {8, 44}}, cyanInk);
        drawPolygon(m_entityMark, {{-44, 13}, {-8, 17}, {-19, 8}, {-57, 5}}, whiteInk);
        drawPolygon(m_entityMark, {{18, 21}, {62, 17}, {48, 8}, {14, 12}}, violetInk);
        drawPolygon(m_entityMark, {{-66, -7}, {-23, -2}, {-31, -12}, {-58, -17}}, cyanInk);
        drawPolygon(m_entityMark, {{5, -3}, {49, 1}, {36, -10}, {1, -13}}, redInk);
        drawPolygon(m_entityMark, {{-37, -34}, {-4, -27}, {-15, -38}, {-49, -45}}, violetInk);
        drawPolygon(m_entityMark, {{20, -31}, {63, -26}, {47, -39}, {14, -41}}, whiteInk);
        // Jagged black voids interrupt the colored signal bands.
        drawPolygon(m_entityMark, {{-14, 62}, {7, 47}, {1, 28}, {-9, 17},
                                   {8, -2}, {-4, -22}, {12, -47}, {-8, -61},
                                   {-24, -35}, {-16, -13}, {-31, 7}, {-20, 28}}, voidInk);
        drawPolygon(m_entityMark, {{-70, 27}, {-56, 34}, {-48, 25}, {-62, 19}}, voidInk);
        drawPolygon(m_entityMark, {{43, 34}, {69, 30}, {57, 21}, {39, 25}}, voidInk);
        drawPolygon(m_entityMark, {{-59, -52}, {-38, -47}, {-46, -61}, {-68, -65}}, voidInk);
        drawPolygon(m_entityMark, {{38, -51}, {65, -47}, {53, -61}, {33, -62}}, voidInk);
        // Scanline tears and isolated pixel fragments.
        m_entityMark->drawSegment({-73, 48}, {-28, 48}, 2.4f, whiteInk);
        m_entityMark->drawSegment({18, 32}, {72, 32}, 3.0f, redInk);
        m_entityMark->drawSegment({-62, -22}, {-12, -22}, 2.0f, cyanInk);
        m_entityMark->drawSegment({16, -17}, {67, -17}, 2.6f, violetInk);
        m_entityMark->drawSegment({-34, -57}, {8, -57}, 2.0f, redInk);
        drawPolygon(m_entityMark, {{-82, 5}, {-73, 12}, {-70, 1}}, whiteInk);
        drawPolygon(m_entityMark, {{76, -5}, {87, 2}, {80, -13}}, cyanInk);
        drawPolygon(m_entityMark, {{-5, 76}, {4, 67}, {0, 58}}, redInk);
        drawPolygon(m_entityMark, {{-2, -73}, {9, -65}, {4, -55}}, violetInk);
        m_entityMark->setOpacity(0);
        m_entityMark->setPosition(m_entityWorldPosition);

    }

    m_warningLabel = CCLabelBMFont::create("MOVE. IT IS LISTENING.", "bigFont.fnt");
    if (m_warningLabel) {
        m_warningLabel->setScale(0.42f);
        m_warningLabel->setColor({150, 35, 50});
        m_warningLabel->setPosition({win.width / 2.0f, win.height * 0.49f});
        this->addChild(m_warningLabel);
    }

    m_worldLayer = CCNode::create();
    if (!m_worldLayer) return false;
    this->addChild(m_worldLayer, 1);
    buildWorldBackdrop();
    // Keep the custom GLES renderer directly under the scene root. The
    // first-person camera already uses world-space player coordinates, so it
    // does not need the moving 2D camera transform. This also avoids nesting
    // the raw-GLES draw pass inside the translated world-layer visit, reducing
    // matrix-stack and render-hook interactions with other Geode mods.
    m_renderer3D = nightmare::world3d::RendererNode::create();
    if (m_renderer3D) this->addChild(m_renderer3D, 2);
    buildNavigation();
    if (m_entityMark) m_worldLayer->addChild(m_entityMark, 5);

    // A more readable little explorer: hood, scarf, jacket, pack, gloves and boots.
    m_playerMarker = CCNode::create();
    if (m_playerMarker) {
        auto* playerInk = CCDrawNode::create();
        if (!playerInk) return false;
        const cocos2d::ccColor4F coat{0.055f, 0.20f, 0.28f, 1.0f};
        const cocos2d::ccColor4F coatLight{0.10f, 0.34f, 0.42f, 1.0f};
        const cocos2d::ccColor4F trim{0.30f, 0.88f, 0.86f, 1.0f};
        const cocos2d::ccColor4F shadow{0.012f, 0.022f, 0.045f, 1.0f};
        const cocos2d::ccColor4F skin{0.72f, 0.48f, 0.34f, 1.0f};
        const cocos2d::ccColor4F scarf{0.72f, 0.16f, 0.20f, 1.0f};
        // Backpack behind the shoulders.
        drawPolygon(playerInk, {{-13, 5}, {-20, 1}, {-19, -13}, {-11, -17},
                                {-7, -7}}, shadow);
        drawPolygon(playerInk, {{-15, 0}, {-19, -2}, {-17, -12}, {-11, -14},
                                {-9, -5}}, coatLight);
        // Hood and face, framed by a short explorer cap.
        drawPolygon(playerInk, {{-11, 10}, {-12, 22}, {-7, 31}, {7, 31},
                                {13, 22}, {11, 9}, {6, 4}, {-7, 4}}, shadow);
        drawPolygon(playerInk, {{-7, 12}, {-8, 22}, {-4, 27}, {5, 27},
                                {9, 21}, {7, 12}, {0, 8}}, skin);
        drawPolygon(playerInk, {{-11, 24}, {-7, 34}, {5, 35}, {12, 28},
                                {7, 27}, {-3, 29}}, coatLight);
        playerInk->drawSegment({-10, 27}, {11, 27}, 2.6f, trim);
        // Jacket, scarf and front seam.
        drawPolygon(playerInk, {{-8, 10}, {8, 10}, {12, -8}, {7, -16},
                                {-7, -16}, {-12, -8}}, coat);
        drawPolygon(playerInk, {{-7, 10}, {0, 4}, {7, 10}, {4, 2},
                                {1, -3}, {-4, 2}}, scarf);
        playerInk->drawSegment({0, -3}, {0, -13}, 1.5f, trim);
        playerInk->drawSegment({-8, 5}, {-16, -5}, 3.8f, coatLight);
        playerInk->drawSegment({8, 5}, {16, -4}, 3.8f, coatLight);
        playerInk->drawDot({-17, -6}, 3.0f, skin);
        playerInk->drawDot({17, -5}, 3.0f, skin);
        // Trousers and sturdy boots.
        playerInk->drawSegment({-5, -14}, {-8, -27}, 4.0f, shadow);
        playerInk->drawSegment({5, -14}, {8, -27}, 4.0f, shadow);
        drawPolygon(playerInk, {{-13, -27}, {-5, -26}, {-4, -30}, {-14, -31}}, coatLight);
        drawPolygon(playerInk, {{5, -26}, {13, -27}, {15, -31}, {5, -30}}, coatLight);
        playerInk->drawSegment({-8, -29}, {-3, -29}, 1.4f, trim);
        playerInk->drawSegment({7, -29}, {12, -29}, 1.4f, trim);
        // Small shoulder strap and pack clasp.
        playerInk->drawSegment({-7, 8}, {7, -10}, 1.4f, trim);
        playerInk->drawDot({-10, -2}, 2.0f, scarf);
        m_playerMarker->addChild(playerInk);
        m_playerMarker->setScale(1.22f);
        m_worldLayer->addChild(m_playerMarker, 3);
        // The 3D avatar replaces the 2D placeholder when the renderer exists.
        m_playerMarker->setVisible(m_renderer3D == nullptr);
    }

    m_playerWorldPosition = cocos2d::CCPoint(1100.0f, 900.0f);
    m_previousPlayerPosition = m_playerWorldPosition;
    m_horrorAI.reset(0x91E10DA5u, {1650.0f, 1080.0f});
    for (int i = 0; i < 63; ++i) {
        const int column = i % 9;
        const int row = i / 9;
        const cocos2d::CCPoint point(180.0f + column * 230.0f, 160.0f + row * 190.0f);
        m_writingPositions.push_back(point);
        auto marker = CCLabelBMFont::create("III", "bigFont.fnt");
        if (!marker) return false;
        marker->setScale(0.62f);
        marker->setColor({185, 165, 125});
        marker->setOpacity(210);
        marker->setPosition(point);
        m_worldLayer->addChild(marker, 2);
        m_writingMarkers.push_back(marker);
    }
    positionPlayer();

    m_resultLabel = CCLabelBMFont::create("DODGE THE RED WARNING", "bigFont.fnt");
    if (m_resultLabel) {
        m_resultLabel->setScale(0.36f);
        m_resultLabel->setColor({120, 110, 130});
        m_resultLabel->setPosition({win.width / 2.0f, win.height * 0.28f});
        this->addChild(m_resultLabel);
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

    // Reading interaction is contextual: the button only appears beside a writing.
    auto readMenu = CCMenu::create();
    auto readSprite = ButtonSprite::create("READ WRITING");
    if (!readMenu || !readSprite) return false;
    readSprite->setScale(0.68f);
    m_readButton = CCMenuItemSpriteExtra::create(readSprite, this, menu_selector(NightmareScene::onReadWriting));
    if (!m_readButton) return false;
    m_readButton->setPosition({0.0f, 0.0f});
    m_readButton->setVisible(false);
    m_readButton->setEnabled(false);
    readMenu->addChild(m_readButton);
    readMenu->setPosition({win.width * 0.78f, win.height * 0.14f});
    this->addChild(readMenu, 10);

    auto compareMenu = CCMenu::create();
    auto compareSprite = ButtonSprite::create("CONNECT STORY");
    if (!compareMenu || !compareSprite) return false;
    compareSprite->setScale(0.48f);
    auto compareButton = CCMenuItemSpriteExtra::create(compareSprite, this, menu_selector(NightmareScene::onConnectStory));
    if (!compareButton) return false;
    compareMenu->addChild(compareButton);
    compareMenu->setPosition({win.width * 0.78f, win.height * 0.065f});
    this->addChild(compareMenu, 10);

    // A real drawn analog pad: translucent base, bright rim, and movable thumb.
    m_joystickBase = CCDrawNode::create();
    m_joystickKnob = CCDrawNode::create();
    if (!m_joystickBase || !m_joystickKnob) return false;
    const cocos2d::ccColor4F padFill{0.12f, 0.18f, 0.25f, 0.34f};
    const cocos2d::ccColor4F padRim{0.42f, 0.58f, 0.70f, 0.72f};
    const cocos2d::ccColor4F thumbFill{0.42f, 0.76f, 0.86f, 0.88f};
    m_joystickBase->drawDot({0.0f, 0.0f}, 48.0f, padFill);
    m_joystickBase->drawSegment({-35.0f, 0.0f}, {35.0f, 0.0f}, 1.6f, padRim);
    m_joystickBase->drawSegment({0.0f, -35.0f}, {0.0f, 35.0f}, 1.6f, padRim);
    m_joystickBase->setPosition({win.width * 0.15f, win.height * 0.17f});
    m_joystickKnob->drawDot({0.0f, 0.0f}, 14.0f, thumbFill);
    m_joystickKnob->drawDot({0.0f, 0.0f}, 5.0f, padRim);
    m_joystickKnob->setPosition(m_joystickBase->getPosition());
    this->addChild(m_joystickBase, 20);
    this->addChild(m_joystickKnob, 21);
    // Explicit one-by-one dispatch is required for the joystick's captured drag.
    this->setTouchMode(kCCTouchesOneByOne);
    this->setTouchPriority(-128);
    this->setTouchEnabled(true);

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
    refreshNearbyWriting();
    this->scheduleUpdate();
    return true;
}

void NightmareScene::registerWithTouchDispatcher() {
    // CCLayer's default registration is a standard multi-touch delegate, which
    // does not deliver ccTouchBegan/ccTouchMoved. The joystick needs a targeted
    // one-finger delegate so it can capture and track one drag reliably.
    if (auto* dispatcher = cocos2d::CCTouchDispatcher::get()) {
        dispatcher->addTargetedDelegate(this, -128, true);
    }
}

void NightmareScene::update(float deltaSeconds) {
    m_controller.update(deltaSeconds);
    if (std::isfinite(deltaSeconds) && deltaSeconds > 0.0f) {
        m_visualClock += std::min(deltaSeconds, 0.1f);
    }
    if (m_joystickTouch) {
        const float moveSpeed = 255.0f;
        const float dt = std::min(std::max(deltaSeconds, 0.0f), 0.05f);
        const float currentX=m_playerWorldPosition.x;
        const float currentY=m_playerWorldPosition.y;
        const float nextX=std::max(80.0f,std::min(2120.0f,
            currentX+m_joystickVector.x*moveSpeed*dt));
        const float nextY=std::max(80.0f,std::min(1420.0f,
            currentY+m_joystickVector.y*moveSpeed*dt));
        const auto blockedAt=[this](float screenX,float screenY) {
            const float worldX=(screenX-1100.0f)/70.0f;
            const float worldZ=(900.0f-screenY)/70.0f;
            const int cellX=static_cast<int>(std::floor(worldX+20.0f));
            const int cellZ=static_cast<int>(std::floor(worldZ+24.0f));
            return m_horrorNavigation.isBlocked(cellX,cellZ);
        };
        if (!blockedAt(nextX,nextY)) {
            m_playerWorldPosition.x=nextX;
            m_playerWorldPosition.y=nextY;
        } else {
            // Axis-separated fallback lets the player slide along trunks and
            // ruins instead of sticking on a diagonal collision.
            if (!blockedAt(nextX,currentY)) m_playerWorldPosition.x=nextX;
            if (!blockedAt(currentX,nextY)) m_playerWorldPosition.y=nextY;
        }
        m_playerLane = m_playerWorldPosition.x < 800.0f ? 0 : (m_playerWorldPosition.x > 1400.0f ? 2 : 1);
        positionPlayer();
        const float magnitude = std::sqrt(m_joystickVector.x * m_joystickVector.x +
                                          m_joystickVector.y * m_joystickVector.y);
        if (m_playerMarker && magnitude > 0.12f) {
            const float heading = std::atan2(m_joystickVector.y, m_joystickVector.x) * 57.2957795f;
            m_playerFacing = m_joystickVector;
            m_playerMarker->setRotation(90.0f - heading);
            m_playerMarker->setPosition({m_playerWorldPosition.x,
                m_playerWorldPosition.y + std::sin(m_visualClock * 17.0f) * 2.0f * magnitude});
        }
    }
    refreshNearbyWriting();
    const auto state = m_controller.snapshot();
    refreshStageText();
    refreshAttackPresentation();

    if (state.attackActive) {
        this->setColor({78, 28, 43});
    } else if (state.stage >= nightmare::EncounterStage::Collapse &&
               std::sin(m_visualClock * 17.0f) > 0.88f) {
        this->setColor({68, 35, 64});
    } else {
        this->setColor({112, 91, 75});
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

    updateEntityAI(std::min(std::max(deltaSeconds, 0.0f), 0.05f), state.stage);
    if (m_entityMark) {
        const bool active = state.stage >= nightmare::EncounterStage::FirstContact &&
                            state.stage <= nightmare::EncounterStage::Hunt;
        if (!active) {
            m_entityMark->setOpacity(0);
        } else {
            const float pulse = 0.30f + 0.42f * std::abs(std::sin(m_visualClock * 8.7f));
            const float stutter = std::sin(m_visualClock * 31.0f) > 0.72f ? 0.04f : 1.0f;
            m_entityMark->setOpacity(static_cast<GLubyte>(m_entityOpacity * pulse * stutter * 255.0f));
            const float distortion = std::sin(m_visualClock * 19.0f);
            m_entityMark->setScaleX(1.45f + distortion * 0.38f);
            m_entityMark->setScaleY(1.55f - distortion * 0.31f);
            m_entityMark->setPosition(m_entityWorldPosition);
            m_entityMark->setRotation(std::sin(m_visualClock * 4.7f) * 5.0f);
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
    m_visualClock = 0.0f;
    m_horrorAI.reset(0x91E10DA5u, {1650.0f, 1080.0f});
    m_entityWorldPosition = cocos2d::CCPoint(1650.0f, 1080.0f);
    m_entityOpacity = 0.0f;
    m_previousPlayerPosition = m_playerWorldPosition;
    m_playerFacing = cocos2d::CCPoint(0.0f, -1.0f);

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

void NightmareScene::buildWorldBackdrop() {
    if (!m_worldLayer) return;
    auto* terrain = cocos2d::CCDrawNode::create();
    if (!terrain) return;
    const cocos2d::ccColor4F ground{0.16f, 0.20f, 0.17f, 1.0f};
    const cocos2d::ccColor4F earth{0.25f, 0.19f, 0.15f, 1.0f};
    const cocos2d::ccColor4F stone{0.31f, 0.32f, 0.29f, 1.0f};
    const cocos2d::ccColor4F stoneDark{0.17f, 0.20f, 0.20f, 1.0f};
    const cocos2d::ccColor4F moss{0.20f, 0.31f, 0.22f, 1.0f};
    const cocos2d::ccColor4F glow{0.35f, 0.53f, 0.49f, 0.28f};
    const cocos2d::ccColor4F bark{0.13f, 0.12f, 0.10f, 1.0f};
    const cocos2d::ccColor4F leaf{0.12f, 0.25f, 0.20f, 1.0f};
    drawPolygon(terrain, {{0,0},{2200,0},{2200,1500},{0,1500}}, ground);
    // Uneven distant ridges and a muted twilight sky band.
    drawPolygon(terrain, {{0,1040},{260,1190},{520,1080},{810,1260},{1080,1110},
                          {1380,1280},{1660,1100},{1930,1210},{2200,1080},{2200,1500},{0,1500}},
                stoneDark);
    drawPolygon(terrain, {{0,0},{2200,0},{2200,520},{1900,470},{1600,560},
                          {1300,450},{980,540},{650,440},{330,520},{0,430}}, earth);
    // A broad, winding worn path gives the world readable color and direction.
    drawPolygon(terrain, {{0,600},{430,690},{790,640},{1080,760},{1390,690},
                          {1740,800},{2200,720},{2200,500},{1750,580},{1400,490},
                          {1080,570},{760,470},{420,530},{0,450}}, earth);
    drawPolygon(terrain, {{0,625},{430,715},{790,665},{1080,785},{1390,715},
                          {1740,825},{2200,745},{2200,715},{1740,790},{1390,680},
                          {1080,750},{790,620},{430,670},{0,580}}, moss);
    // Ruined walls, broken pillars, and lintels.
    for (int i = 0; i < 5; ++i) {
        const float x = 260.0f + i * 390.0f;
        drawPolygon(terrain, {{x,820},{x+72,820},{x+72,1080},{x,1080}}, stone);
        drawPolygon(terrain, {{x-14,1080},{x+86,1080},{x+75,1102},{x-4,1102}}, stoneDark);
        drawPolygon(terrain, {{x+10,850},{x+24,850},{x+24,1040},{x+10,1040}}, glow);
        if (i != 2) drawPolygon(terrain, {{x-28,1080},{x+110,1080},{x+94,1120},{x-12,1120}}, stoneDark);
    }
    drawPolygon(terrain, {{190,1110},{520,1110},{520,1155},{190,1155}}, stone);
    drawPolygon(terrain, {{1660,1040},{1960,1040},{1960,1080},{1660,1080}}, stone);
    // Tree trunks and layered canopies frame the clearing.
    for (int i = 0; i < 12; ++i) {
        const float x = 70.0f + i * 185.0f;
        const float y = 930.0f + (i % 3) * 90.0f;
        drawPolygon(terrain, {{x-12,y-120},{x+12,y-120},{x+18,y+40},{x-18,y+40}}, bark);
        terrain->drawDot({x,y+65}, 55.0f, leaf);
        terrain->drawDot({x-28,y+34}, 38.0f, leaf);
        terrain->drawDot({x+31,y+38}, 42.0f, leaf);
        terrain->drawSegment({x-9,y-5},{x-48,y+35},5.0f,bark);
        terrain->drawSegment({x+8,y+3},{x+49,y+44},5.0f,bark);
    }
    // Mossy stones and scattered pale grass tufts break up the ground plane.
    for (int i = 0; i < 28; ++i) {
        const float x = 55.0f + static_cast<float>((i * 173) % 2070);
        const float y = 70.0f + static_cast<float>((i * 97) % 390);
        terrain->drawDot({x,y}, 8.0f + static_cast<float>(i % 5) * 3.0f, moss);
        terrain->drawSegment({x-5,y+2},{x-13,y+12},2.0f,glow);
        terrain->drawSegment({x+3,y+1},{x+10,y+14},2.0f,glow);
    }
    m_worldLayer->addChild(terrain, 0);
}

void NightmareScene::buildNavigation() {
    // The navigation obstacles match the 3D renderer's tree trunks, ruins,
    // and large stones. Canopies remain traversable; solid bases do not.
    const auto blockDisc = [this](float x, float z, float radius) {
        for (int cz=0; cz<m_horrorNavigation.depth(); ++cz) {
            for (int cx=0; cx<m_horrorNavigation.width(); ++cx) {
                const float wx=-20.0f+(static_cast<float>(cx)+0.5f);
                const float wz=-24.0f+(static_cast<float>(cz)+0.5f);
                const float dx=wx-x, dz=wz-z;
                if (dx*dx+dz*dz<=radius*radius) m_horrorNavigation.setBlocked(cx,cz);
            }
        }
    };
    blockDisc(-8.0f,-4.0f,1.45f);
    blockDisc(-13.0f,-12.0f,1.65f);
    blockDisc(8.0f,-7.0f,1.55f);
    blockDisc(14.0f,-16.0f,1.65f);
    blockDisc(-4.8f,-18.0f,0.85f);
    blockDisc(5.5f,-21.0f,0.95f);
    blockDisc(-5.5f,-5.0f,0.95f);
    blockDisc(5.8f,-10.0f,0.9f);
}

void NightmareScene::updateEntityAI(float deltaSeconds, nightmare::EncounterStage stage) {
    const bool active = stage >= nightmare::EncounterStage::FirstContact &&
                        stage <= nightmare::EncounterStage::Hunt;
    const float dt = std::isfinite(deltaSeconds) ? std::min(std::max(deltaSeconds, 0.0f), 0.05f) : 0.0f;
    const cocos2d::CCPoint velocity{
        dt > 0.0f ? (m_playerWorldPosition.x - m_previousPlayerPosition.x) / dt : 0.0f,
        dt > 0.0f ? (m_playerWorldPosition.y - m_previousPlayerPosition.y) / dt : 0.0f
    };
    m_previousPlayerPosition = m_playerWorldPosition;

    const nightmare::world3d::Vec3 player3D{
        (m_playerWorldPosition.x-1100.0f)/70.0f,
        0.0f,
        (900.0f-m_playerWorldPosition.y)/70.0f
    };
    const bool horrorVisible=m_horrorNavigation.hasLineOfSight(
        player3D,m_horrorNavPosition);
    const auto state = m_horrorAI.update(
        dt,
        {m_playerWorldPosition.x, m_playerWorldPosition.y},
        {velocity.x, velocity.y},
        {m_playerFacing.x, m_playerFacing.y},
        active,
        horrorVisible,
        {90.0f, 90.0f},
        {2110.0f, 1410.0f}
    );
    m_entityWorldPosition = cocos2d::CCPoint(state.position.x, state.position.y);
    m_entityOpacity = state.opacity;
    if (m_renderer3D) {
        const nightmare::world3d::Vec3 desiredPosition{
            (state.position.x - 1100.0f) / 70.0f,
            0.0f,
            (900.0f - state.position.y) / 70.0f
        };
        // Vanishing remains an instantaneous supernatural teleport. During
        // stalking/feints, the signal follows an A* route around solid scenery.
        if (state.behavior == nightmare::HorrorBehavior::Vanishing) {
            m_horrorNavPosition=desiredPosition;
            m_horrorPath.clear();
            m_horrorPathIndex=0;
            m_horrorRepathTimer=0.0f;
        } else {
            m_horrorRepathTimer-=dt;
            const float goalDx=desiredPosition.x-m_horrorLastGoal.x;
            const float goalDz=desiredPosition.z-m_horrorLastGoal.z;
            if (m_horrorRepathTimer<=0.0f || goalDx*goalDx+goalDz*goalDz>2.25f) {
                m_horrorLastGoal=desiredPosition;
                m_horrorPath=m_horrorNavigation.findPath(m_horrorNavPosition,desiredPosition);
                m_horrorPathIndex=m_horrorPath.size()>1 ? 1u : 0u;
                m_horrorRepathTimer=0.28f;
            }
            if (!m_horrorPath.empty() && m_horrorPathIndex<m_horrorPath.size()) {
                auto waypoint=m_horrorPath[m_horrorPathIndex];
                const float dx=waypoint.x-m_horrorNavPosition.x;
                const float dz=waypoint.z-m_horrorNavPosition.z;
                const float distance=std::sqrt(dx*dx+dz*dz);
                const float travel=4.2f*dt;
                if (distance<=std::max(travel,0.12f)) {
                    m_horrorNavPosition=waypoint;
                    if (m_horrorPathIndex+1<m_horrorPath.size()) ++m_horrorPathIndex;
                } else if (distance>0.0001f) {
                    m_horrorNavPosition.x+=dx/distance*travel;
                    m_horrorNavPosition.z+=dz/distance*travel;
                }
            }
        }
        m_renderer3D->setHorrorPose(m_horrorNavPosition, state.opacity, m_visualClock);
        if (m_entityMark) m_entityMark->setVisible(false);
    } else if (m_entityMark) {
        m_entityMark->setVisible(true);
        m_entityMark->setPosition(m_entityWorldPosition);
    }
}

void NightmareScene::positionPlayer() {
    if (!m_worldLayer) return;
    if (m_renderer3D) {
        const nightmare::world3d::Vec3 position{
            (m_playerWorldPosition.x - 1100.0f) / 70.0f,
            0.0f,
            (900.0f - m_playerWorldPosition.y) / 70.0f
        };
        const nightmare::world3d::Vec3 forward{
            m_playerFacing.x, 0.0f, m_playerFacing.y
        };
        m_renderer3D->setPlayerPose(position, forward);
    }
    auto* director = CCDirector::sharedDirector();
    if (!director) return;
    const auto win = director->getWinSize();
    if (m_playerMarker && m_playerMarker->isVisible()) {
        m_playerMarker->setPosition(m_playerWorldPosition);
    }
    const float minX = std::min(0.0f, win.width - 2200.0f);
    const float minY = std::min(0.0f, win.height - 1500.0f);
    const float cameraX = std::max(minX, std::min(0.0f, win.width * 0.5f - m_playerWorldPosition.x));
    const float cameraY = std::max(minY, std::min(0.0f, win.height * 0.5f - m_playerWorldPosition.y));
    m_worldLayer->setPosition({cameraX, cameraY});
}

void NightmareScene::refreshNearbyWriting() {
    float closestDistance = 72.0f;
    int closest = -1;
    for (int i = 0; i < static_cast<int>(m_writingPositions.size()); ++i) {
        const auto point = m_writingPositions[static_cast<std::size_t>(i)];
        const float dx = point.x - m_playerWorldPosition.x;
        const float dy = point.y - m_playerWorldPosition.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance < closestDistance) {
            closestDistance = distance;
            closest = i;
        }
    }
    m_nearbyWriting = closest;
    if (m_readButton) {
        m_readButton->setVisible(closest >= 0);
        m_readButton->setEnabled(closest >= 0);
    }
    if (m_resultLabel && closest >= 0) {
        const auto message = std::string("ANCIENT WRITING NEARBY: ") + std::to_string(closest + 1);
        m_resultLabel->setString(message.c_str());
    }
}

bool NightmareScene::ccTouchBegan(CCTouch* touch, CCEvent*) {
    if (!touch || m_joystickTouch || !m_joystickBase) return false;
    // Touch locations arrive in GL/world coordinates; convert to this layer's
    // local space so the pad still works if the scene/layer is transformed.
    const auto point = this->convertToNodeSpace(touch->getLocation());
    const auto origin = m_joystickBase->getPosition();
    const float dx = point.x - origin.x;
    const float dy = point.y - origin.y;
    // A generous activation ring makes the small mobile control easy to grab.
    if (dx * dx + dy * dy > 92.0f * 92.0f) return false;
    m_joystickTouch = touch;
    m_joystickVector = cocos2d::CCPoint(0.0f, 0.0f);
    if (m_joystickKnob) m_joystickKnob->setPosition(origin);
    return true;
}

void NightmareScene::ccTouchMoved(CCTouch* touch, CCEvent*) {
    if (!touch || touch != m_joystickTouch || !m_joystickBase || !m_joystickKnob) return;
    const auto point = this->convertToNodeSpace(touch->getLocation());
    const auto origin = m_joystickBase->getPosition();
    float dx = point.x - origin.x;
    float dy = point.y - origin.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    const float radius = 64.0f;
    if (length > radius && length > 0.0f) {
        dx = dx / length * radius;
        dy = dy / length * radius;
    }
    m_joystickVector = cocos2d::CCPoint(dx / radius, dy / radius);
    const float magnitude = std::sqrt(m_joystickVector.x * m_joystickVector.x +
                                      m_joystickVector.y * m_joystickVector.y);
    if (magnitude > 1.0f) {
        m_joystickVector.x /= magnitude;
        m_joystickVector.y /= magnitude;
    }
    m_joystickKnob->setPosition({origin.x + dx, origin.y + dy});
}

void NightmareScene::ccTouchEnded(CCTouch* touch, CCEvent*) {
    if (touch != m_joystickTouch) return;
    m_joystickTouch = nullptr;
    m_joystickVector = cocos2d::CCPoint(0.0f, 0.0f);
    if (m_joystickKnob && m_joystickBase) m_joystickKnob->setPosition(m_joystickBase->getPosition());
}

void NightmareScene::ccTouchCancelled(CCTouch* touch, CCEvent* event) {
    ccTouchEnded(touch, event);
}

void NightmareScene::onReadWriting(CCObject*) {
    if (m_nearbyWriting < 0 || m_nearbyWriting >= 63) return;
    const auto index = static_cast<std::size_t>(m_nearbyWriting);
    if (index >= nightmare::ancientWritingTexts.size()) {
        if (m_resultLabel) m_resultLabel->setString("THIS ANCIENT INSCRIPTION HAS NOT BEEN TRANSLATED YET.");
        return;
    }
    const auto writing = static_cast<nightmare::AncientWriting>(m_nearbyWriting);
    const bool firstRead = m_notebook.read(writing);
    const std::string heading = "ANCIENT WRITING " + std::to_string(index + 1);
    auto* writingPopup = FLAlertLayer::create(
        heading.c_str(),
        nightmare::ancientWritingTexts[index],
        "CLOSE"
    );
    if (writingPopup) {
        writingPopup->show();
        if (!firstRead && m_resultLabel) {
            m_resultLabel->setString("THIS INSCRIPTION IS ALREADY IN YOUR NOTES.");
        }
    } else if (m_resultLabel) {
        m_resultLabel->setString("THE INSCRIPTION COULD NOT BE OPENED. YOUR DISCOVERY IS STILL RECORDED.");
    }
    if (index < m_writingMarkers.size()) {
        m_writingMarkers[index]->setColor({95, 175, 190});
        m_writingMarkers[index]->setOpacity(255);
    }
    refreshNearbyWriting();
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
