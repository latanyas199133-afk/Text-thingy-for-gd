#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "encounter/NightmareScene.hpp"

using namespace geode::prelude;

// This hook adds only an opt-in menu entry. It does not hook PlayLayer,
// level loading, retry, or any save/account/level persistence API.
class $modify(NightmareMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto sprite = ButtonSprite::create("NIGHTMARE ENGINE");
        if (!sprite) {
            log::error("Nightmare Engine: could not create menu button sprite");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(NightmareMenuLayer::onNightmareEngine)
        );

        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition(
            CCDirector::sharedDirector()->getWinSize().width - 112.0f,
            CCDirector::sharedDirector()->getWinSize().height * 0.56f
        );
        menu->setID("nightmare-engine-menu"_spr);
        this->addChild(menu, 100);

        return true;
    }

    void onNightmareEngine(CCObject*) {
        auto scene = NightmareScene::createScene();
        if (!scene) {
            FLAlertLayer::create(
                "Nightmare Engine",
                "The horror arena could not be opened. Your normal levels were not started.",
                "OK"
            )->show();
            return;
        }

        CCDirector::sharedDirector()->pushScene(scene);
    }
};
