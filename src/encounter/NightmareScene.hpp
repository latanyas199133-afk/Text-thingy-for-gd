#pragma once

#include <Geode/Geode.hpp>

#include "EncounterController.hpp"
#include "MysteryNotebook.hpp"
#include "SceneLifecycle.hpp"

class NightmareScene final : public cocos2d::CCLayerColor {
public:
    static cocos2d::CCScene* createScene();

    bool init() override;
    void update(float deltaSeconds) override;
    void onExit() override;

    void onReturnToMenu(cocos2d::CCObject*);
    void onMoveLeft(cocos2d::CCObject*);
    void onMoveRight(cocos2d::CCObject*);
    void onReadFirstWriting(cocos2d::CCObject*);
    void onReadSecondWriting(cocos2d::CCObject*);
    void onReadThirdWriting(cocos2d::CCObject*);
    void onConnectStory(cocos2d::CCObject*);

private:
    void refreshStageText();\n    void refreshWritingSelection();
    void refreshAttackPresentation();
    void positionPlayer();
    int laneForAttack(std::uint32_t attackIndex) const;

    nightmare::EncounterController m_controller;
    nightmare::MysteryNotebook m_notebook;
    cocos2d::CCLabelBMFont* m_stageLabel = nullptr;
    cocos2d::CCLabelBMFont* m_entityMark = nullptr;
    cocos2d::CCLabelBMFont* m_corruptionOverlay = nullptr;
    cocos2d::CCLabelBMFont* m_warningLabel = nullptr;
    cocos2d::CCLabelBMFont* m_playerMarker = nullptr;
    cocos2d::CCLabelBMFont* m_resultLabel = nullptr;
    cocos2d::CCLabelBMFont* m_stabilityLabel = nullptr;
    cocos2d::CCLabelBMFont* m_notebookLabel = nullptr;\n    cocos2d::CCLabelBMFont* m_writingSelectionLabel = nullptr;\n    int m_selectedWriting = 0;
    int m_playerLane = 1;
    int m_stability = 3;
    std::uint32_t m_lastResolvedAttack = 0;
    std::uint32_t m_survivedAttacks = 0;
    int m_lastTeleportSlot = -1;
    float m_visualClock = 0.0f;
    nightmare::SceneLifecycle m_lifecycle;

    void resetEncounterPresentation();
};
