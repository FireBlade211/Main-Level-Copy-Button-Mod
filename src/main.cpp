/**
 * Include the Geode headers.
 */
#include <Geode/Geode.hpp>

/**
 * Brings cocos2d and all Geode namespaces to the current scope.
 */
using namespace geode::prelude;

// Include utilities.
#include "utils.h"

/**
 * `$modify` lets you extend and modify GD's classes.
 * To hook a function in Geode, simply $modify the class
 * and write a new function definition with the signature of
 * the function you want to hook.
 *
 * Here we use the overloaded `$modify` macro to set our own class name,
 * so that we can use it for button callbacks.
 *
 * Notice the header being included, you *must* include the header for
 * the class you are modifying, or you will get a compile error.
 *
 * Another way you could do this is like this:
 *
 * struct MyMenuLayer : Modify<MyMenuLayer, MenuLayer> {};
 */
#include <Geode/modify/LevelSelectLayer.hpp>
class $modify(MyLevelSelectLayer, LevelSelectLayer) {
	struct Fields {
		Button* m_copyButton;
	};

	/**
	 * Typically classes in GD are initialized using the `init` function, (though not always!),
	 * so here we use it to add our own button to the bottom menu.
	 *
	 * Note that for all hooks, your signature has to *match exactly*,
	 * `void init()` would not place a hook!
	*/
	bool init(int page) {
		/**
		 * We call the original init function so that the
		 * original class is properly initialized.
		 */
		if (!LevelSelectLayer::init(page)) {
			return false;
		}

		/**
		 * See this page for more info about buttons
		 * https://docs.geode-sdk.org/tutorials/buttons
		*/
		auto sprite = CCSprite::createWithSpriteFrameName("GJ_duplicateBtn_001.png");
		sprite->setScaleX(0.8f);
		sprite->setScaleY(0.8f);

		m_fields->m_copyButton = Button::createWithNode(
			sprite,
			/**
			 * Here we use the name we set earlier for our modify class.
			*/
			[this](Button*) {
				onCopyButton();
			}
		);

		/**
		 * Here we access the `bottom-menu` node by its ID, and add our button to it.
		 * Node IDs are a Geode feature, see this page for more info about it:
		 * https://docs.geode-sdk.org/tutorials/nodetree
		*/
		m_fields->m_copyButton->setPosition({26, 248});
		addChild(m_fields->m_copyButton);

		/**
		 * The `_spr` string literal operator just prefixes the string with
		 * your mod id followed by a slash. This is good practice for setting your own node ids.
		*/
		m_fields->m_copyButton->setID("copy-button"_spr);

		/**
		 * We update the layout of the menu to ensure that our button is properly placed.
		 * This is yet another Geode feature, see this page for more info about it:
		 * https://docs.geode-sdk.org/tutorials/layouts
		*/
		// auto layout = SimpleAxisLayout::create(Axis::Column);
		// layout->setCrossAxisDirection(AxisDirection::RightToLeft);
		// layout->setMainAxisDirection(AxisDirection::TopToBottom);
		// layout->setMainAxisScaling(AxisScaling::Fit);
		// layout->setCrossAxisScaling(AxisScaling::Fit);
		// layout->setMainAxisAlignment(MainAxisAlignment::Start);

		// auto padding = Padding::uniform(0.0f);
		// padding.top = 72.0f;

		// layout->setPadding(padding);
		// layout->setGap(4.0f);

		//menu->setLayout(layout);
		//menu->updateLayout();

		// Hide the button if we're on the last or second-to-last page (the tower).
		auto pageCount = m_scrollLayer->getTotalPages();
		m_fields->m_copyButton->setVisible(page < pageCount - 2);

		/**
		 * We return `true` to indicate that the class was properly initialized.
		 */
		return true;
	}

	/**
	 * This is the callback function for the button we created earlier.
	 * The signature for button callbacks must always be the same,
	 * return type `void` and taking a `CCObject*`.
	*/
	void onCopyButton() {
		createQuickPopup(
			"Clone Level",
			"Create a <cl>copy</c> of this <cg>level</c>?",
			"No", "Yes",
			300.0f,
			[this](auto, bool btn2) {
				if (btn2) {
					auto pageIndex = m_scrollLayer->m_page;
					auto pageCount = m_scrollLayer->getTotalPages();

					pageIndex %= pageCount;
					if (pageIndex < 0)
						pageIndex += pageCount;

					GJGameLevel* level = LevelTools::getLevel(pageIndex + 1, false);

					if (level) {
						auto manager = GameLevelManager::sharedState();

						auto newLevel = manager->createNewLevel();
						newLevel->copyLevelInfo(level);

						if (!convertGoldCoins(level, newLevel))
						{
							manager->deleteLevel(newLevel);
							return;
						}
						
						// Navigate to the level.
						manager->gotoLevelPage(newLevel);
					}
				}
			},
			true, true
		);
	}

	void pageChanged() {
		auto pageIndex = m_scrollLayer->m_page;
		auto pageCount = m_scrollLayer->getTotalPages();

		pageIndex %= pageCount;
		if (pageIndex < 0)
			pageIndex += pageCount;

		m_fields->m_copyButton->setVisible(pageIndex < pageCount - 2);
	}

	void onNext(CCObject* sender) {
		LevelSelectLayer::onNext(sender);
		pageChanged();
	}

	void onPrev(CCObject* sender) {
		LevelSelectLayer::onPrev(sender);
		pageChanged();
	}
};