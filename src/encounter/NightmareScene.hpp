#pragma once

#include <Geode/Geode.hpp>

#include "EncounterController.hpp"
#include "HorrorAI.hpp"
#include "RendererNode3D.hpp"
#include "Navigation3D.hpp"
#include "MysteryNotebook.hpp"
#include "SceneLifecycle.hpp"

#include <vector>

class NightmareScene final : public cocos2d::CCLayerColor {
public:
    static cocos2d::CCScene* createScene();

    bool init() override;
    void update(float deltaSeconds) override;
    void onExit() override;
    void registerWithTouchDispatcher() override;

    void onReturnToMenu(cocos2d::CCObject*);
    void onReadWriting(cocos2d::CCObject*);
    bool ccTouchBegan(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void ccTouchMoved(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void ccTouchEnded(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void ccTouchCancelled(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void onConnectStory(cocos2d::CCObject*);

private:
    void refreshStageText();
    void refreshNearbyWriting();
    void refreshAttackPresentation();
    void positionPlayer();
    int laneForAttack(std::uint32_t attackIndex) const;
    void updateEntityAI(float deltaSeconds, nightmare::EncounterStage stage);
    void buildWorldBackdrop();
    void buildNavigation();

    nightmare::EncounterController m_controller;
    nightmare::HorrorAI m_horrorAI;
    nightmare::MysteryNotebook m_notebook;
    cocos2d::CCLabelBMFont* m_stageLabel = nullptr;
    cocos2d::CCDrawNode* m_entityMark = nullptr;
    cocos2d::CCLabelBMFont* m_corruptionOverlay = nullptr;
    cocos2d::CCLabelBMFont* m_warningLabel = nullptr;
    cocos2d::CCNode* m_playerMarker = nullptr;
    cocos2d::CCLabelBMFont* m_resultLabel = nullptr;
    cocos2d::CCLabelBMFont* m_stabilityLabel = nullptr;
    cocos2d::CCLabelBMFont* m_notebookLabel = nullptr;
    cocos2d::CCNode* m_worldLayer = nullptr;
    nightmare::world3d::RendererNode* m_renderer3D = nullptr;
    nightmare::world3d::NavigationGrid m_horrorNavigation{41, 40, -20.0f, -24.0f, 1.0f};
    nightmare::world3d::Vec3 m_horrorNavPosition{7.857f, 0.0f, -2.571f};
    std::vector<nightmare::world3d::Vec3> m_horrorPath;
    std::size_t m_horrorPathIndex = 0;
    nightmare::world3d::Vec3 m_horrorLastGoal{0.0f, 0.0f, 0.0f};
    float m_horrorRepathTimer = 0.0f;
    CCMenuItemSpriteExtra* m_readButton = nullptr;
    cocos2d::CCDrawNode* m_joystickBase = nullptr;
    cocos2d::CCDrawNode* m_joystickKnob = nullptr;
    std::vector<cocos2d::CCPoint> m_writingPositions;
    std::vector<cocos2d::CCLabelBMFont*> m_writingMarkers;
    cocos2d::CCPoint m_playerWorldPosition{1100.0f, 900.0f};
    cocos2d::CCPoint m_joystickVector{0.0f, 0.0f};
    cocos2d::CCPoint m_playerFacing{0.0f, -1.0f};
    cocos2d::CCTouch* m_joystickTouch = nullptr;
    int m_nearbyWriting = -1;
    int m_playerLane = 1;
    int m_stability = 3;
    std::uint32_t m_lastResolvedAttack = 0;
    std::uint32_t m_survivedAttacks = 0;
    float m_visualClock = 0.0f;
    float m_entityOpacity = 0.0f;
    cocos2d::CCPoint m_entityWorldPosition{1650.0f, 1080.0f};
    cocos2d::CCPoint m_previousPlayerPosition{1100.0f, 900.0f};
    nightmare::SceneLifecycle m_lifecycle;

    void resetEncounterPresentation();
};
