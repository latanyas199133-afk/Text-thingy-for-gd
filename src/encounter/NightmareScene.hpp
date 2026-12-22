#pragma once

#include <Geode/Geode.hpp>

#include "EncounterController.hpp"

class NightmareScene final : public cocos2d::CCLayerColor {
public:
    static cocos2d::CCScene* createScene();

    bool init() override;
    void update(float deltaSeconds) override;
    void onExit() override;

    void onReturnToMenu(cocos2d::CCObject*);

private:
    void refreshStageText();

    nightmare::EncounterController m_controller;
    cocos2d::CCLabelBMFont* m_stageLabel = nullptr;
    cocos2d::CCLabelBMFont* m_entityMark = nullptr;
    float m_visualClock = 0.0f;
};
