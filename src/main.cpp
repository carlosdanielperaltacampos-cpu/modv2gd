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

        void addRule(float y, float width, ccColor4B color, float x = 0.f) {
            auto* rule = CCLayerColor::create(color, width, 1.f);
            if (!rule) return;
            m_mainLayer->addChildAtPosition(rule, Anchor::Center, ccp(x, y));
        }

        void addStatCard(float x, char const* caption, ccColor4B accent, CCLabelBMFont*& valueLabel) {
            auto* card = CCLayerColor::create({ 13, 30, 49, 250 }, 108.f, 56.f);
            if (!card) return;
            card->setAnchorPoint({ 0.5f, 0.5f });

            auto* topAccent = CCLayerColor::create(accent, 108.f, 2.f);
            if (topAccent) {
                topAccent->setPosition({ 54.f, 55.f });
                card->addChild(topAccent);
            }

            auto* sideAccent = CCLayerColor::create(accent, 3.f, 42.f);
            if (sideAccent) {
                sideAccent->setPosition({ 3.f, 28.f });
                card->addChild(sideAccent);
            }

            auto* captionLabel = makeLabel(caption, "bigFont.fnt", 0.33f);
            if (captionLabel) {
                captionLabel->setColor({ 153, 190, 218 });
                captionLabel->setAnchorPoint({ 0.5f, 0.5f });
                captionLabel->setPosition({ 56.f, 40.f });
                card->addChild(captionLabel);
            }

            valueLabel = makeLabel("--", "bigFont.fnt", 0.72f);
            if (valueLabel) {
                valueLabel->setColor({ 244, 250, 255 });
                valueLabel->setAnchorPoint({ 0.5f, 0.5f });
                valueLabel->setPosition({ 56.f, 17.f });
                card->addChild(valueLabel);
            }

            m_mainLayer->addChildAtPosition(card, Anchor::Center, ccp(x, -20.f));
        }

        void refreshStats() {
            auto const& data = session();
            auto const current = std::clamp(data.currentPercent, 0.f, 100.f);

            if (m_currentValue) {
                auto value = std::to_string(static_cast<int>(std::lround(current))) + "%";
                m_currentValue->setString(value.c_str());
            }
            if (m_bestValue) {
                auto value = std::to_string(static_cast<int>(std::lround(data.bestPercent))) + "%";
                m_bestValue->setString(value.c_str());
            }
            if (m_deathsValue) {
                m_deathsValue->setString(std::to_string(data.deaths).c_str());
            }
            if (m_attemptValue) {
                auto value = std::to_string(data.deaths + 1);
                m_attemptValue->setString(value.c_str());
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                if (!m_recentLabels[i]) continue;
                auto const count = data.recentDeaths.size();
                if (i < count) {
                    auto const marker = data.recentDeaths[count - 1 - i];
                    auto value = std::to_string(marker) + "%";
                    m_recentLabels[i]->setString(value.c_str());
                    m_recentLabels[i]->setColor({ 255, 220, 139 });
                } else {
                    m_recentLabels[i]->setString("--");
                    m_recentLabels[i]->setColor({ 104, 139, 166 });
                }
            }
        }

        void onResetSession(CCObject*) {
            auto& data = session();
            data.currentPercent = 0.f;
            data.bestPercent = 0.f;
            data.deaths = 0;
            data.recentDeaths.clear();
            data.duplicateDeathGuard = 0.f;
            refreshStats();
        }

        void onDone(CCObject*) {
            this->onClose(nullptr);
        }

    protected:
        bool init() override {
            if (!Popup::init(420.f, 310.f, "GJ_square01.png")) return false;

            this->setID("nerxzuz.runmemory/popup");
            this->setTitle("RUN MEMORY");

            // A restrained dark telemetry panel keeps the original popup footprint
            // while giving the interface a sharper, more futuristic structure.
            auto* innerPanel = CCLayerColor::create({ 8, 19, 33, 155 }, 386.f, 264.f);
            if (innerPanel) {
                innerPanel->setAnchorPoint({ 0.5f, 0.5f });
                m_mainLayer->addChildAtPosition(innerPanel, Anchor::Center, ccp(0.f, -3.f));
            }

            addRule(125.f, 350.f, { 45, 126, 164, 210 });
            addRule(-124.f, 350.f, { 37, 91, 124, 190 });

            auto* eyebrow = makeLabel("RUNMEMORY  /  SESSION MONITOR", "bigFont.fnt", 0.40f);
            if (eyebrow) {
                eyebrow->setColor({ 119, 205, 231 });
                m_mainLayer->addChildAtPosition(eyebrow, Anchor::Center, ccp(-12.f, 112.f));
            }

            auto* liveChip = CCLayerColor::create({ 22, 83, 91, 245 }, 48.f, 18.f);
            if (liveChip) {
                liveChip->setAnchorPoint({ 0.5f, 0.5f });
                m_mainLayer->addChildAtPosition(liveChip, Anchor::Center, ccp(151.f, 112.f));
                auto* liveText = makeLabel("LIVE", "bigFont.fnt", 0.34f);
                if (liveText) {
                    liveText->setColor({ 174, 249, 229 });
                    liveText->setPosition({ 24.f, 9.f });
                    liveChip->addChild(liveText);
                }
            }

            auto* progressPanel = CCLayerColor::create({ 13, 35, 56, 245 }, 196.f, 66.f);
            if (progressPanel) {
                progressPanel->setAnchorPoint({ 0.5f, 0.5f });
                m_mainLayer->addChildAtPosition(progressPanel, Anchor::Center, ccp(0.f, 61.f));
            }
            auto* progressAccent = CCLayerColor::create({ 60, 193, 231, 255 }, 196.f, 2.f);
            if (progressAccent) {
                m_mainLayer->addChildAtPosition(progressAccent, Anchor::Center, ccp(0.f, 94.f));
            }

            auto* currentCaption = makeLabel("CURRENT PROGRESS", "bigFont.fnt", 0.39f);
            if (currentCaption) {
                currentCaption->setColor({ 145, 190, 216 });
                m_mainLayer->addChildAtPosition(currentCaption, Anchor::Center, ccp(0.f, 78.f));
            }

            m_currentValue = makeLabel("0%", "bigFont.fnt", 1.12f);
            if (m_currentValue) {
                m_currentValue->setColor({ 246, 252, 255 });
                m_mainLayer->addChildAtPosition(m_currentValue, Anchor::Center, ccp(0.f, 51.f));
            }

            // The entire stat row is shifted another 7 points to the left.
            addStatCard(-121.f, "BEST", { 255, 190, 91, 255 }, m_bestValue);
            addStatCard(-25.f, "DEATHS", { 255, 111, 139, 255 }, m_deathsValue);
            addStatCard(71.f, "ATTEMPT", { 83, 220, 181, 255 }, m_attemptValue);

            addRule(-52.f, 320.f, { 39, 82, 111, 190 });
            auto* historyTitle = makeLabel("RECENT DEATHS  /  NEWEST FIRST", "bigFont.fnt", 0.35f);
            if (historyTitle) {
                historyTitle->setColor({ 147, 186, 211 });
                m_mainLayer->addChildAtPosition(historyTitle, Anchor::Center, ccp(0.f, -61.f));
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                auto* cell = CCLayerColor::create({ 15, 35, 55, 250 }, 46.f, 28.f);
                if (!cell) continue;
                cell->setAnchorPoint({ 0.5f, 0.5f });

                auto* cellAccent = CCLayerColor::create({ 54, 153, 184, 255 }, 46.f, 1.f);
                if (cellAccent) {
                    cellAccent->setPosition({ 23.f, 27.f });
                    cell->addChild(cellAccent);
                }

                auto* label = makeLabel("--", "bigFont.fnt", 0.43f);
                if (label) {
                    label->setAnchorPoint({ 0.5f, 0.5f });
                    label->setPosition({ 23.f, 14.f });
                    cell->addChild(label);
                    m_recentLabels[i] = label;
                }
                const float x = -132.5f + 53.f * static_cast<float>(i);
                m_mainLayer->addChildAtPosition(cell, Anchor::Center, ccp(x, -88.f));
            }

            auto* hint = makeLabel("TRACK YOUR RUN. BEAT YOUR BEST.", "bigFont.fnt", 0.31f);
            if (hint) {
                hint->setColor({ 102, 145, 174 });
                m_mainLayer->addChildAtPosition(hint, Anchor::Center, ccp(0.f, -113.f));
            }

            auto* menu = CCMenu::create();
            if (!menu) return false;
            menu->setPosition({ 0.f, 0.f });

            auto* resetSprite = ButtonSprite::create("RESET SESSION", 0.56f);
            auto* resetButton = CCMenuItemSpriteExtra::create(
                resetSprite, this, menu_selector(RunMemoryPopup::onResetSession)
            );
            if (resetButton) {
                resetButton->setPosition({ -88.f, -137.f });
                menu->addChild(resetButton);
            }

            auto* doneSprite = ButtonSprite::create("DONE", 0.66f);
            auto* doneButton = CCMenuItemSpriteExtra::create(
                doneSprite, this, menu_selector(RunMemoryPopup::onDone)
            );
            if (doneButton) {
                doneButton->setPosition({ 91.f, -137.f });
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

        // Dual mode can report both players almost together; count one run death.
        if (data.duplicateDeathGuard <= 0.f) {
            data.currentPercent = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
            data.bestPercent = std::max(data.bestPercent, data.currentPercent);
            data.recentDeaths.push_back(static_cast<int>(std::lround(data.currentPercent)));
            ++data.deaths;
            if (data.recentDeaths.size() > 6) data.recentDeaths.erase(data.recentDeaths.begin());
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
        if (auto* popup = RunMemoryPopup::create()) popup->show();
    }

    void customSetup() {
        PauseLayer::customSetup();
        auto* menu = this->getChildByIDRecursive("left-button-menu");
        if (!menu) menu = this->getChildByIDRecursive("right-button-menu");
        if (!menu) {
            log::warn("RunMemory: could not find a pause-menu button container.");
            return;
        }

        auto* icon = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!icon) {
            log::error("RunMemory: could not create the pause-menu button icon.");
            return;
        }
        icon->setScale(0.72f);

        auto* button = CCMenuItemExt::createSpriteExtra(
            icon, [this](CCMenuItemSpriteExtra*) { this->onOpenRunMemory(nullptr); }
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
