#include <Geode/modify/LevelSearchLayer.hpp>
#include "../Layers/TinyListLayer.hpp"

using namespace geode::prelude;

class $modify(TinyLevelSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;

        auto filterMenu = getChildByID("other-filter-menu");
        if (!filterMenu) return true;

        auto spr = CircleButtonSprite::createWithSprite(
            "listIcon.png"_spr, 0.9f,
            CircleBaseColor::DarkPurple, CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this,
            menu_selector(TinyLevelSearchLayer::onTinyList)
        );
        btn->setID("tiny-list-button"_spr);

        filterMenu->addChild(btn);
        filterMenu->updateLayout();

        return true;
    }

    void onTinyList(CCObject* sender) {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, TinyListLayer::scene()));
    }
};
