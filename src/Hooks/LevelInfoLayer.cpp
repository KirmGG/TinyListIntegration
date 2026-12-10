#include <Geode/modify/LevelInfoLayer.hpp>
#include "../TinyList.hpp"

using namespace geode::prelude;

class $modify(TinyLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (!level || level->m_levelType == GJLevelType::Main || level->m_levelType == GJLevelType::Editor) return true;

        auto placement = TinyList::find(level->m_levelID.value());
        if (!placement) return true;

        auto downloadsIcon = getChildByID("downloads-icon");
        auto lengthIcon = getChildByID("length-icon");

        if (
            !downloadsIcon || !m_downloadsLabel || !lengthIcon || !m_lengthLabel || !m_exactLengthLabel ||
            !m_likesIcon || !m_likesLabel || !m_orbsIcon || !m_orbsLabel
        ) return true;

        downloadsIcon->setPositionY(downloadsIcon->getPositionY() + 14.0f - 4.0f);
        m_downloadsLabel->setPositionY(m_downloadsLabel->getPositionY() + 14.0f - 4.0f);
        m_likesIcon->setPositionY(m_likesIcon->getPositionY() + 14.0f - 2.0f);
        m_likesLabel->setPositionY(m_likesLabel->getPositionY() + 14.0f - 2.0f);
        lengthIcon->setPositionY(lengthIcon->getPositionY() + 14.0f);
        m_lengthLabel->setPositionY(m_lengthLabel->getPositionY() + 14.0f);
        m_exactLengthLabel->setPositionY(m_exactLengthLabel->getPositionY() + 14.0f);
        m_orbsIcon->setPositionY(m_orbsIcon->getPositionY() + 14.0f + 2.0f);
        m_orbsLabel->setPositionY(m_orbsLabel->getPositionY() + 14.0f + 2.0f);

        float iconX = lengthIcon->getPositionX() + lengthIcon->getContentWidth() / 2.0f;
        float iconY =
            m_orbsIcon->isVisible()
            ? m_orbsIcon->getPositionY() - (downloadsIcon->getPositionY() - m_likesIcon->getPositionY())
            : lengthIcon->getPositionY() - (m_likesIcon->getPositionY() - lengthIcon->getPositionY());

        auto icon = CCSprite::create("listIcon.png"_spr);
        icon->setScale(23.0f / icon->getContentWidth());
        icon->setPosition({ iconX, iconY });
        icon->setID("tiny-list-icon"_spr);
        addChild(icon);

        auto label = CCLabelBMFont::create(
            fmt::format("#{} {}", placement->place, TinyList::NAMES[placement->list]).c_str(),
            "bigFont.fnt"
        );
        label->setAnchorPoint({ 0.0f, 0.5f });
        label->setPosition({ m_lengthLabel->getPositionX(), iconY });
        label->limitLabelWidth(110.0f, 0.5f, 0.1f);
        label->setID("tiny-list-label"_spr);
        addChild(label);

        return true;
    }
};
