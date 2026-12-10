#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/async.hpp>
#include "../TinyList.hpp"

#if GEODE_COMP_GD_VERSION >= 22091
using PageInfoString = std::string;
#else
using PageInfoString = gd::string;
#endif

class TinyListLayer : public cocos2d::CCLayer, SetIDPopupDelegate, LevelManagerDelegate {
public:
	static TinyListLayer* create();
	static cocos2d::CCScene* scene();

	void keyDown(cocos2d::enumKeyCodes, double delta) override;
	void keyBackClicked() override;
	virtual void onExit() override;

	void onBack();

protected:
	geode::async::TaskHolder<geode::Result<TinyList::Lists>> m_download;
	std::vector<int> m_levels;
	int m_list = 0;

	GJListLayer* m_levelList = nullptr;
	cocos2d::CCLabelBMFont* m_errorMessage = nullptr;
	geode::LoadingSpinner* m_loadingSpinner = nullptr;
	geode::LoadingSpinner* m_updateSpinner = nullptr;

	cocos2d::CCLabelBMFont* m_levelsCountLabel = nullptr;
	cocos2d::CCLabelBMFont* m_pageLabel = nullptr;

	cocos2d::CCMenu* m_pageMenu = nullptr;
	std::vector<ButtonSprite*> m_tabs;
	CCMenuItemSpriteExtra* m_leftBtn = nullptr;
	CCMenuItemSpriteExtra* m_rightBtn = nullptr;
	CCMenuItemSpriteExtra* m_firstBtn = nullptr;
	CCMenuItemSpriteExtra* m_lastBtn = nullptr;

	int m_page = 1;
	int m_lvlsPerPage = 10;

	bool init() override;
	void download(bool full);
	void selectList(int list);
	void populateList();
	void page(int page);
	void setupPageInfo(PageInfoString, const char*) override;
	void showLoading(bool show = true);
	void loadLevelsFinished(cocos2d::CCArray* levels, const char* key, int) override;
	virtual void loadLevelsFailed(char const* key) override;
	void setIDPopupClosed(SetIDPopup*, int) override;

	int calculateMaxPage();
};
