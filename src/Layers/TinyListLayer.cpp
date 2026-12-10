#include "TinyListLayer.hpp"
#include "../Utils/CalculateCoverScale.hpp"
#include <random>

using namespace geode::prelude;

TinyListLayer* TinyListLayer::create() {
	auto ret = new TinyListLayer();
	if (ret->init()) {
		ret->autorelease();
		return ret;
	}
	CC_SAFE_DELETE(ret);
	return nullptr;
}

CCScene* TinyListLayer::scene() {
	auto ret = CCScene::create();
	AppDelegate::get()->m_runningScene = ret;
	ret->addChild(TinyListLayer::create());
	return ret;
}

constexpr const char* TINY_LIST_INFO =
"Levels from <cp>tinygdps.ru/demonlist</c>.\n"
"Switch to <cy>TinyGDPS</c> in <cg>GDPS Switcher</c> to open them.";

// Based on GDLListLayer from Global List Integration by XBOCTATUK,
// which started from hiimjasmine00's Integrated DemonList.
bool TinyListLayer::init() {
	if (!CCLayer::init()) return false;

	setID("TinyListLayer");

	auto winSize = CCDirector::get()->getWinSize();

	auto bg = CCSprite::create("list-bg.png"_spr);
	bg->setAnchorPoint({ 0.5f, 0.5f });
	bg->setScale(Utils::calculateCoverScale(winSize, bg->getContentSize()));
	bg->setPosition({ winSize.width / 2, winSize.height / 2 });
	bg->setZOrder(0);
	bg->setID("background");
	addChild(bg);

	m_levelsCountLabel = CCLabelBMFont::create("", "goldFont.fnt");
	m_levelsCountLabel->setAnchorPoint({ 1.0f, 1.0f });
	m_levelsCountLabel->setScale(0.45f);
	m_levelsCountLabel->setPosition({ winSize.width - 7.0f, winSize.height - 3.0f });
	m_levelsCountLabel->setID("level-count-label");
	addChild(m_levelsCountLabel);

	m_levelList = GJListLayer::create(
		nullptr,
		"TinyGDPS Demonlist",
		{ 20, 23, 38, 255 },
		356.0f, 220.0f, 0);
	m_levelList->setPosition(winSize / 2.0f - m_levelList->getContentSize() / 2.0f);
	m_levelList->setID("GJListLayer");
	addChild(m_levelList, 5);

	// the site's look: a thin purple border instead of the wooden frame
	for (auto child : CCArrayExt<CCNode*>(m_levelList->getChildren())) {
		if (typeinfo_cast<CCSprite*>(child)) child->setVisible(false);
	}
	auto border = CCDrawNode::create();
	border->drawRect(
		CCPoint{ 0.0f, 0.0f }, CCPoint{ m_levelList->getContentSize() },
		{ 0.0f, 0.0f, 0.0f, 0.0f }, 1.0f, { 45 / 255.0f, 33 / 255.0f, 88 / 255.0f, 1.0f }
	);
	border->setID("border");
	m_levelList->addChild(border, 10);

	m_errorMessage = CCLabelBMFont::create("", "bigFont.fnt");
	m_errorMessage->setScale(0.6f);
	m_errorMessage->setPosition(m_levelList->getContentSize() / 2.0f);
	m_errorMessage->setAlignment(CCTextAlignment::kCCTextAlignmentCenter);
	m_errorMessage->setID("error-message");
	m_levelList->addChild(m_errorMessage, 5);

	auto btnsMenu = CCMenu::create();
	btnsMenu->setPosition({ 0.0f, 0.0f });
	btnsMenu->setID("buttons-menu");
	addChild(btnsMenu, 2);

	auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	auto backBtn = CCMenuItemExt::createSpriteExtra(
		backSpr, [this](auto) { onBack(); }
	);
	backBtn->setPosition({ 24.0f, winSize.height - 23.0f });
	backBtn->setID("back-button");
	btnsMenu->addChild(backBtn);

	auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
	m_leftBtn = CCMenuItemExt::createSpriteExtra(
		leftSpr, [this](auto) { page(m_page - 1); }
	);
	m_leftBtn->setPosition({ 24.0f, winSize.height / 2.0f });
	m_leftBtn->setID("prev-page-button");
	btnsMenu->addChild(m_leftBtn);

	auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
	rightSpr->setFlipX(true);
	m_rightBtn = CCMenuItemExt::createSpriteExtra(
		rightSpr, [this](auto) { page(m_page + 1); }
	);
	m_rightBtn->setPosition({ winSize.width - 24.0f, winSize.height / 2.0f });
	m_rightBtn->setID("next-page-button");
	btnsMenu->addChild(m_rightBtn);

	auto infoBtn = InfoAlertButton::create(
		"TinyGDPS Demonlist", TINY_LIST_INFO, 1.0f
	);
	infoBtn->setPosition({ 30.0f, 30.0f });
	infoBtn->setID("info-button");
	btnsMenu->addChild(infoBtn);

	auto refreshSpr = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
	auto refreshBtn = CCMenuItemExt::createSpriteExtra(
		refreshSpr, [this](auto) { download(true); }
	);
	refreshBtn->setPosition({
		winSize.width - refreshSpr->getContentWidth() / 2.0f - 4.0f, refreshSpr->getContentHeight() / 2.0f + 4.0f
	});
	refreshBtn->setID("refresh-button");
	btnsMenu->addChild(refreshBtn);

	m_updateSpinner = LoadingSpinner::create(20.0f);
	m_updateSpinner->setPosition({
		refreshBtn->getPositionX() - refreshSpr->getContentWidth() / 2.0f - 16.0f, refreshBtn->getPositionY()
	});
	m_updateSpinner->setVisible(false);
	m_updateSpinner->setID("update-spinner");
	addChild(m_updateSpinner, 10);

	auto tabsMenu = CCMenu::create();
	for (int i = 0; i < static_cast<int>(TinyList::NAMES.size()); i++) {
		auto spr = ButtonSprite::create(TinyList::NAMES[i], 90, true, "bigFont.fnt", "GJ_button_04.png", 30.0f, 0.7f);
		spr->setScale(0.7f);
		m_tabs.push_back(spr);

		auto btn = CCMenuItemExt::createSpriteExtra(
			spr, [this, i](auto) { if (i != m_list) selectList(i); }
		);
		btn->setID(fmt::format("tab-{}", i));
		tabsMenu->addChild(btn);
	}
	tabsMenu->setLayout(RowLayout::create()->setGap(6.0f));
	tabsMenu->setContentSize({ 300.0f, 30.0f });
	tabsMenu->ignoreAnchorPointForPosition(false);
	tabsMenu->setAnchorPoint({ 0.5f, 0.5f });
	tabsMenu->setPosition({ winSize.width / 2.0f, 24.0f });
	tabsMenu->setID("tabs-menu");
	tabsMenu->updateLayout();
	addChild(tabsMenu, 2);

	auto pageSpr = CCSprite::create("GJ_button_02.png");
	pageSpr->setScale(0.7f);
	m_pageLabel = CCLabelBMFont::create("1", "bigFont.fnt");
	m_pageLabel->setScale(0.8f);
	m_pageLabel->setPosition(pageSpr->getContentSize() / 2.0f);
	pageSpr->addChild(m_pageLabel);
	auto pageBtn = CCMenuItemExt::createSpriteExtra(
		pageSpr, [this](auto) {
			auto popup = SetIDPopup::create(
				m_page, 1, calculateMaxPage(),
				"Go to Page", "Go", true, 1, 60.0f, false, false
			);
			popup->m_delegate = this;
			popup->show();
		}
	);
	pageBtn->setID("page-button");

	auto randomBtn = CCMenuItemExt::createSpriteExtraWithFilename(
		"randomBtnSpr.png"_spr, 0.9f, [this](auto) {
			static std::mt19937 mt(std::random_device{}());
			page(
				std::uniform_int_distribution<int>(
					1, calculateMaxPage()
				)(mt)
			);
		}
	);
	randomBtn->setID("random-button");

	m_pageMenu = CCMenu::createWithItem(pageBtn);
	m_pageMenu->setLayout(
		ColumnLayout::create()
		->setAxisAlignment(AxisAlignment::End)
		->setAxisReverse(true)
	);
	m_pageMenu->setAnchorPoint({ 1.0f, 1.0f });
	m_pageMenu->setPosition({ winSize.width - 3.0f, winSize.height - 25.5f });
	m_pageMenu->addChild(randomBtn);
	m_pageMenu->setID("page-menu");
	btnsMenu->addChild(m_pageMenu);

	auto lastArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
	lastArrow->setFlipX(true);
	auto otherLastArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
	otherLastArrow->setPosition(lastArrow->getContentSize() / 2.0f + CCPoint{ 20.0f, 0.0f });
	otherLastArrow->setFlipX(true);
	lastArrow->addChild(otherLastArrow);
	lastArrow->setScale(0.4f);
	m_lastBtn = CCMenuItemExt::createSpriteExtra(
		lastArrow, [this](auto) { page(calculateMaxPage()); }
	);
	m_lastBtn->setID("last-button");
	m_pageMenu->addChild(m_lastBtn);

	m_pageMenu->updateLayout();

	auto firstArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
	auto otherFirstArrow = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
	otherFirstArrow->setPosition(firstArrow->getContentSize() / 2.0f - ccp( 20.0f, 0.0f ));
	firstArrow->addChild(otherFirstArrow);
	firstArrow->setScale(0.4f);
	m_firstBtn = CCMenuItemExt::createSpriteExtra(
		firstArrow, [this](auto) { page(1); }
	);
	m_firstBtn->setID("first-button");
	m_firstBtn->setPosition({
		17.625f, m_pageMenu->getPositionY() - m_pageMenu->getContentHeight() + m_lastBtn->getPositionY()
	});
	btnsMenu->addChild(m_firstBtn);

	m_loadingSpinner = LoadingSpinner::create(65.0f);
	m_loadingSpinner->setAnchorPoint({ 0.5f, 0.5f });
	m_loadingSpinner->setPosition(winSize / 2.0f);
	m_loadingSpinner->setID("loading-spinner");
	addChild(m_loadingSpinner, 10);

	setKeypadEnabled(true);
	setKeyboardEnabled(true);

	selectList(0);
	download(false);

	return true;
}

void TinyListLayer::download(bool full) {
	m_updateSpinner->setVisible(true);

	m_download.spawn(TinyList::download(full), [this](Result<TinyList::Lists> result) {
		m_updateSpinner->setVisible(false);

		if (result.isErr()) {
			log::error("Failed to load the lists: {}", result.unwrapErr());

			if (TinyList::hasCache()) {
				Notification::create("Could not update, showing the saved list", NotificationIcon::Error)->show();
				return;
			}

			showLoading(false);
			m_errorMessage->setString("Failed to load the list.\nTry again later.");
			m_errorMessage->setVisible(true);
			return;
		}

		if (TinyList::update(std::move(result).unwrap())) selectList(m_list);
	});
}

void TinyListLayer::selectList(int list) {
	m_list = list;
	for (int i = 0; i < static_cast<int>(m_tabs.size()); i++) {
		m_tabs[i]->updateBGImage(i == list ? "GJ_button_01.png" : "GJ_button_04.png");
	}

	m_levels.clear();
	for (auto const& level : TinyList::get()[list]) m_levels.push_back(level.levelID);

	m_page = 1;
	showLoading();
	if (TinyList::hasCache()) populateList();
}

void TinyListLayer::populateList() {
	if (m_levels.empty()) {
		loadLevelsFinished(CCArray::create(), "", 0);
		m_levelsCountLabel->setString("0 levels");

		m_errorMessage->setString("No levels in this list.");
		m_errorMessage->setVisible(true);
		return;
	}

	auto glm = GameLevelManager::get();
	glm->m_levelManagerDelegate = this;

	size_t begin = m_lvlsPerPage * (m_page-1);
	size_t end = std::min(
		static_cast<size_t>(m_lvlsPerPage * m_page),
		m_levels.size()
	);

	std::string searchQuery;
	for (size_t i = begin; i < end; i++) {
		if (i > begin) searchQuery += ",";
		searchQuery += std::to_string(m_levels[i]);
	}

	auto searchObject = GJSearchObject::create(SearchType::Type26);
	searchObject->m_searchQuery = searchQuery;

	std::string key = searchObject->getKey();
	if (auto storedLevels = glm->getStoredOnlineLevels(
		key.substr(std::max<ptrdiff_t>(0, key.size() - 256)).data()
	)) {
		loadLevelsFinished(storedLevels, "", 0);
		setupPageInfo("", "");
	}
	else {
		glm->getOnlineLevels(searchObject);
	}
}

void TinyListLayer::loadLevelsFinished(CCArray* levels, const char*, int) {
	// the server returns levels sorted by ID, not in list order
	std::vector<GJGameLevel*> sorted;
	for (auto level : CCArrayExt<GJGameLevel*>(levels)) sorted.push_back(level);
	std::ranges::stable_sort(sorted, {}, [this](GJGameLevel* level) {
		return std::ranges::find(m_levels, level->m_levelID.value()) - m_levels.begin();
	});

	auto ordered = CCArray::create();
	for (auto level : sorted) ordered->addObject(level);

	if (auto listView = m_levelList->m_listView) {
		listView->removeFromParent();
		listView->release();
	}

#if GEODE_COMP_GD_VERSION == 22081
	// 5 is the level list in GD 2.2081, newer bindings have the 2.2091 values
	auto listType = static_cast<BoomListType>(5);
#else
	auto listType = BoomListType::Level;
#endif
	auto listView = CustomListView::create(
		ordered, listType, 190.0f, 356.0f
	);
	listView->retain();
	for (auto cell : CCArrayExt<TableViewCell*>(listView->m_tableView->m_cellArray)) {
		cell->m_backgroundLayer->setColor(
			cell->m_indexPath.m_row % 2 ? ccColor3B{ 25, 28, 46 } : ccColor3B{ 20, 23, 38 }
		);
	}
	m_levelList->addChild(listView, 6, 9);
	m_levelList->m_listView = listView;

	m_pageLabel->setString(fmt::to_string(m_page).c_str());
	m_pageLabel->limitLabelWidth( 32.0f, 0.8f, 0.4f );

	showLoading(false);
}

void TinyListLayer::loadLevelsFailed(char const* key) {
	showLoading(false);
	if (auto listView = m_levelList->m_listView) listView->setVisible(false);

	m_errorMessage->setString("Failed to load levels.\nAre you on TinyGDPS?");
	m_errorMessage->setVisible(true);
}

void TinyListLayer::page(int page) {
	int maxPage = calculateMaxPage();
	m_page = std::clamp(page, 1, maxPage);

	showLoading();
	populateList();
}

void TinyListLayer::setupPageInfo(PageInfoString, const char*) {
	m_levelsCountLabel->setString(
		fmt::format("{} to {} of {}",
			m_lvlsPerPage * (m_page-1) + 1,
			std::min(static_cast<int>(m_levels.size()), m_page * m_lvlsPerPage),
			m_levels.size()).c_str()
		);
	m_levelsCountLabel->limitLabelWidth( 100.0f, 0.6f, 0.0f );
}

void TinyListLayer::setIDPopupClosed(SetIDPopup*, int page) {
	m_page = std::clamp(page, 1, calculateMaxPage());
	showLoading();
	populateList();
}

void TinyListLayer::showLoading(bool show) {
	m_errorMessage->setVisible(false);

	m_loadingSpinner->setVisible(show);
	if (auto listView = m_levelList->m_listView) listView->setVisible(!show);
	m_levelsCountLabel->setVisible(!show);

	int maxPage = calculateMaxPage();
	bool showPages = !show && m_levels.size() > m_lvlsPerPage;
	m_leftBtn->setVisible(showPages && m_page > 1);
	m_rightBtn->setVisible(showPages && m_page < maxPage);
	m_firstBtn->setVisible(showPages && m_page > 1);
	m_lastBtn->setVisible(showPages && m_page < maxPage);
	m_pageMenu->setVisible(showPages);
}

int TinyListLayer::calculateMaxPage() {
	return std::max(
		1, (static_cast<int>(m_levels.size()) + m_lvlsPerPage - 1) / m_lvlsPerPage
	);
}

void TinyListLayer::keyDown(enumKeyCodes key, double d) {
	switch (key) {
	case KEY_Left:
	case CONTROLLER_Left:
		if (m_leftBtn->isVisible()) page(m_page - 1);
		break;
	case KEY_Right:
	case CONTROLLER_Right:
		if (m_rightBtn->isVisible()) page(m_page + 1);
		break;
	default:
		CCLayer::keyDown(key, d);
		break;
	}
}

void TinyListLayer::keyBackClicked() {
	onBack();
}

void TinyListLayer::onExit() {
	auto glm = GameLevelManager::get();
	if (glm->m_levelManagerDelegate == this) {
		glm->m_levelManagerDelegate = nullptr;
	}

	CCLayer::onExit();
}

void TinyListLayer::onBack() {
	CCDirector::get()->popSceneWithTransition(0.5f, kPopTransitionFade);
}
