#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    struct RunSession {
        PlayLayer* owner = nullptr;
        float currentPercent = 0.f;
        float bestPercent = 0.f;
        float duplicateDeathGuard = 0.f;
        int deaths = 0;
        std::vector<int> recentDeaths;
    };

    RunSession& session() {
        static RunSession data;
        return data;
    }

    void beginSessionFor(PlayLayer* layer) {
        auto& data = session();
        if (data.owner == layer) return;

        data = RunSession{};
        data.owner = layer;
    }

    class RunMemoryPopup final : public Popup {
        CCLabelBMFont* m_currentValue = nullptr;
        CCLabelBMFont* m_bestValue = nullptr;
        CCLabelBMFont* m_deathsValue = nullptr;
        CCLabelBMFont* m_attemptValue = nullptr;
        std::array<CCLabelBMFont*, 6> m_recentLabels{};

        CCLabelBMFont* makeLabel(char const* text, char const* font, float scale) {
            auto* label = CCLabelBMFont::create(text, font);
            if (!label) return nullptr;
            label->setScale(scale);
            return label;
        }

        void addStatCard(float x, char const* caption, ccColor4B accent, CCLabelBMFont*& valueLabel) {
            auto* card = CCLayerColor::create({ 18, 36, 62, 235 }, 102.f, 66.f);
            if (!card) return;

            card->setAnchorPoint({ 0.5f, 0.5f });

            auto* stripe = CCLayerColor::create(accent, 3.f, 66.f);
            if (stripe) {
                stripe->setPosition({ 0.f, 0.f });
                card->addChild(stripe);
            }

            auto* captionLabel = makeLabel(caption, "chatFont.fnt", 0.43f);
            if (captionLabel) {
                captionLabel->setColor({ 190, 210, 235 });
                captionLabel->setPosition({ 55.f, 49.f });
                card->addChild(captionLabel);
            }

            valueLabel = makeLabel("--", "bigFont.fnt", 0.78f);
            if (valueLabel) {
                valueLabel->setColor({ 255, 255, 255 });
                valueLabel->setPosition({ 55.f, 23.f });
                card->addChild(valueLabel);
            }

            m_mainLayer->addChildAtPosition(card, Anchor::Center, ccp(x, 27.f));
        }

        void refreshStats() {
            auto const& data = session();

            if (m_currentValue) {
                m_currentValue->setString((std::to_string(static_cast<int>(std::lround(data.currentPercent))) + "%").c_str());
            }
            if (m_bestValue) {
                m_bestValue->setString((std::to_string(static_cast<int>(std::lround(data.bestPercent))) + "%").c_str());
            }
            if (m_deathsValue) {
                m_deathsValue->setString(std::to_string(data.deaths).c_str());
            }
            if (m_attemptValue) {
                m_attemptValue->setString(("ATTEMPT " + std::to_string(data.deaths + 1)).c_str());
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                if (!m_recentLabels[i]) continue;

                auto const count = data.recentDeaths.size();
                if (i < count) {
                    auto const marker = data.recentDeaths[count - 1 - i];
                    m_recentLabels[i]->setString((std::to_string(marker) + "%").c_str());
                    m_recentLabels[i]->setColor({ 255, 220, 112 });
                } else {
                    m_recentLabels[i]->setString("--");
                    m_recentLabels[i]->setColor({ 135, 155, 180 });
                }
            }
        }

        void onResetSession(CCObject*) {
            auto& data = session();
            data.deaths = 0;
            data.recentDeaths.clear();
            data.duplicateDeathGuard = 0.f;
            data.bestPercent = data.currentPercent;
            refreshStats();
        }

        void onDone(CCObject*) {
            this->onClose(nullptr);
        }

    protected:
        bool init() override {
            if (!Popup::init(370.f, 250.f, "GJ_square01.png")) return false;

            this->setID("nerxzuz.runmemory/popup");
            this->setTitle("RUN MEMORY");

            auto* subtitle = makeLabel("YOUR CURRENT LEVEL SESSION", "chatFont.fnt", 0.48f);
            if (subtitle) {
                subtitle->setColor({ 150, 205, 245 });
                m_mainLayer->addChildAtPosition(subtitle, Anchor::Center, ccp(0.f, 88.f));
            }

            addStatCard(-112.f, "CURRENT", { 63, 190, 255, 255 }, m_currentValue);
            addStatCard(0.f, "SESSION BEST", { 255, 193, 65, 255 }, m_bestValue);
            addStatCard(112.f, "DEATHS", { 255, 104, 132, 255 }, m_deathsValue);

            m_attemptValue = makeLabel("ATTEMPT 1", "chatFont.fnt", 0.43f);
            if (m_attemptValue) {
                m_attemptValue->setColor({ 175, 195, 220 });
                m_mainLayer->addChildAtPosition(m_attemptValue, Anchor::Center, ccp(0.f, -17.f));
            }

            auto* historyTitle = makeLabel("RECENT DEATHS  //  NEWEST FIRST", "chatFont.fnt", 0.43f);
            if (historyTitle) {
                historyTitle->setColor({ 165, 190, 218 });
                m_mainLayer->addChildAtPosition(historyTitle, Anchor::Center, ccp(0.f, -43.f));
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                auto* cell = CCLayerColor::create({ 23, 48, 77, 230 }, 42.f, 25.f);
                if (cell) {
                    cell->setAnchorPoint({ 0.5f, 0.5f });
                    auto* label = makeLabel("--", "bigFont.fnt", 0.48f);
                    if (label) {
                        label->setPosition({ 21.f, 12.f });
                        cell->addChild(label);
                        m_recentLabels[i] = label;
                    }
                    const float x = -140.f + 48.f * static_cast<float>(i) + 21.f;
                    m_mainLayer->addChildAtPosition(cell, Anchor::Center, ccp(x, -68.f));
                }
            }

            auto* menu = CCMenu::create();
            if (!menu) return false;
            menu->setPosition({ 0.f, 0.f });

            auto* resetSprite = ButtonSprite::create("RESET SESSION", 0.58f);
            auto* resetButton = CCMenuItemSpriteExtra::create(
                resetSprite, this, menu_selector(RunMemoryPopup::onResetSession)
            );
            if (resetButton) {
                resetButton->setPosition({ -76.f, -105.f });
                menu->addChild(resetButton);
            }

            auto* doneSprite = ButtonSprite::create("DONE", 0.68f);
            auto* doneButton = CCMenuItemSpriteExtra::create(
                doneSprite, this, menu_selector(RunMemoryPopup::onDone)
            );
            if (doneButton) {
                doneButton->setPosition({ 82.f, -105.f });
                menu->addChild(doneButton);
            }

            m_mainLayer->addChildAtPosition(menu, Anchor::Center);
            refreshStats();
            return true;
        }

    public:
        static RunMemoryPopup* create() {
            auto* ret = new RunMemoryPopup();
            if (ret && ret->init()) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }
    };
}

class $modify(RunMemoryPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        beginSessionFor(this);
        auto& data = session();
        data.duplicateDeathGuard = std::max(0.f, data.duplicateDeathGuard - dt);
        data.currentPercent = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
        data.bestPercent = std::max(data.bestPercent, data.currentPercent);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        beginSessionFor(this);
        auto& data = session();

        // Geometry Dash can report both players in dual mode nearly together.
        // Treat the pair as one run death to keep the attempt counter meaningful.
        if (data.duplicateDeathGuard <= 0.f) {
            data.currentPercent = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
            data.bestPercent = std::max(data.bestPercent, data.currentPercent);
            data.recentDeaths.push_back(static_cast<int>(std::lround(data.currentPercent)));
            ++data.deaths;

            if (data.recentDeaths.size() > 6) {
                data.recentDeaths.erase(data.recentDeaths.begin());
            }
            data.duplicateDeathGuard = 0.20f;
        }

        PlayLayer::destroyPlayer(player, object);
    }

    void onExit() {
        auto& data = session();
        if (data.owner == this) data.owner = nullptr;
        PlayLayer::onExit();
    }
};

class $modify(RunMemoryPauseLayer, PauseLayer) {
    void onOpenRunMemory(CCObject*) {
        if (auto* popup = RunMemoryPopup::create()) {
            popup->show();
        }
    }

    void customSetup() {
        PauseLayer::customSetup();

        auto* menu = this->getChildByIDRecursive("left-button-menu");
        if (!menu) menu = this->getChildByIDRecursive("right-button-menu");
        if (!menu) {
            log::warn("RunMemory: could not find a pause-menu button container.");
            return;
        }

        // Reuse Geometry Dash's own options icon inside its circular menu button.
        auto* icon = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!icon) {
            log::error("RunMemory: could not create the pause-menu button icon.");
            return;
        }
        icon->setScale(0.72f);

        auto* button = CCMenuItemExt::createSpriteExtra(
            icon,
            [this](CCMenuItemSpriteExtra*) {
                this->onOpenRunMemory(nullptr);
            }
        );
        if (!button) return;

        button->setID("nerxzuz.runmemory/pause-button");
        menu->addChild(button);
        menu->updateLayout();
    }
};

$on_mod(Loaded) {
    log::info("RunMemory loaded. Open the pause menu to view your session statistics.");
}
