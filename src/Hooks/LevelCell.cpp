#include <Geode/modify/LevelCell.hpp>
#include "../TinyList.hpp"

using namespace geode::prelude;

class $modify(TinyLevelCell, LevelCell) {
    void loadFromLevel(GJGameLevel* level) {
        LevelCell::loadFromLevel(level);

        if (!level || level->m_levelType == GJLevelType::Main || level->m_levelType == GJLevelType::Editor) return;

        auto placement = TinyList::find(level->m_levelID.value());
        if (!placement) return;

        auto downloadsIcon = m_mainLayer->getChildByID("downloads-icon");
        auto downloadsLabel = m_mainLayer->getChildByID("downloads-label");
        auto likesIcon = m_mainLayer->getChildByID("likes-icon");
        auto likesLabel = m_mainLayer->getChildByID("likes-label");
        auto orbsIcon = m_mainLayer->getChildByID("orbs-icon");
        auto orbsLabel = m_mainLayer->getChildByID("orbs-label");

        if ( !downloadsIcon || !downloadsLabel || !likesIcon || !likesLabel ) return;

        float likesLabelPos = likesLabel->getPositionX() + likesLabel->getScaledContentWidth();
        float likesIconPos = likesIcon->getPositionX() - likesIcon->getScaledContentWidth() / 2.0f;
        float downloadsLabelPos = downloadsLabel->getPositionX() + downloadsLabel->getScaledContentWidth();

        float iconX = (
            orbsLabel
            ? orbsLabel->getPositionX() + orbsLabel->getScaledContentWidth() + (likesIconPos - downloadsLabelPos)
            : likesLabelPos + (likesIconPos - downloadsLabelPos)
        )
        + (m_compactView ? 9.2f : 13.8f) / 2.0f;

        auto icon = CCSprite::create("listIcon.png"_spr);
        icon->setScale((m_compactView ? 9.2f : 13.8f) / icon->getContentWidth());
        icon->setPosition({ iconX, m_compactView ? 8.5f : 14.0f });
        icon->setID("tiny-list-icon"_spr);
        m_mainLayer->addChild(icon);

        float labelX = iconX + icon->getScaledContentWidth() / 2.0f + (m_compactView ? 5.4f : 3.1f);

        auto label = CCLabelBMFont::create(fmt::format("#{}", placement->place).c_str(), "bigFont.fnt");
        label->setScale(m_compactView ? 0.3 : 0.4f);
        label->setAnchorPoint({ 0.0f, 0.5f });
        label->setPosition({ labelX, m_compactView ? 8.5f : 14.0f });
        label->setID("tiny-list-label"_spr);
        m_mainLayer->addChild(label);

        if (label->getPositionX() + 50.0f > 350.0f) {
            float gap = ((label->getPositionX() + 50.0f) - 350.0f) / (orbsIcon ? 4.0f : 3.0f);

            downloadsIcon->setPositionX(downloadsIcon->getPositionX() - gap);
            downloadsLabel->setPositionX(downloadsLabel->getPositionX() - gap);
            likesIcon->setPositionX(likesIcon->getPositionX() - gap * 2.0f);
            likesLabel->setPositionX(likesLabel->getPositionX() - gap * 2.0f);
            icon->setPositionX(icon->getPositionX() - gap * (orbsIcon ? 4.0f : 3.0f));
            label->setPositionX(label->getPositionX() - gap * (orbsIcon ? 4.0f : 3.0f));
            if (orbsIcon) orbsIcon->setPositionX(orbsIcon->getPositionX() - gap * 3.0f);
            if (orbsLabel) orbsLabel->setPositionX(orbsLabel->getPositionX() - gap * 3.0f);
        }
    }
};
