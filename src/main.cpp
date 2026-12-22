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

        auto* director = CCDirector::sharedDirector();
        if (!director) {
            log::error("Nightmare Engine: director unavailable; menu entry skipped");
            return true;
        }

        auto* sprite = ButtonSprite::create("NIGHTMARE ENGINE");
        auto* menu = CCMenu::create();
        if (!sprite || !menu) {
            log::error("Nightmare Engine: could not create menu controls");
            return true;
        }

        auto* button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(NightmareMenuLayer::onNightmareEngine)
        );
        if (!button) {
            log::error("Nightmare Engine: could not create menu button");
            return true;
        }

        menu->addChild(button);
        const auto win = director->getWinSize();
        menu->setPosition(win.width - 112.0f, win.height * 0.56f);
        menu->setID("nightmare-engine-menu"_spr);
        this->addChild(menu, 100);

        return true;
    }

    void onNightmareEngine(CCObject*) {
        auto* director = CCDirector::sharedDirector();
        if (!director) {
            log::error("Nightmare Engine: director unavailable; arena was not opened");
            return;
        }

        auto* scene = NightmareScene::createScene();
        if (!scene) {
            auto* alert = FLAlertLayer::create(
                "Nightmare Engine",
                "The horror arena could not be opened. Your normal levels were not started.",
                "OK"
            );
            if (alert) {
                alert->show();
            }
            return;
        }

        director->pushScene(scene);
    }
};
