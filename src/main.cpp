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
            auto* card = CCLayerColor::create({ 28, 41, 60, 255 }, 94.f, 54.f);
            if (!card) return;
            card->setAnchorPoint({ 0.5f, 0.5f });

            // A single color marker identifies each statistic without
            // adding heavy borders or competing with the values.
            auto* accentBar = CCLayerColor::create(accent, 3.f, 34.f);
            if (accentBar) {
                accentBar->setPosition({ 2.f, 10.f });
                card->addChild(accentBar);
            }

            auto* captionLabel = makeLabel(caption, "bigFont.fnt", 0.32f);
            if (captionLabel) {
                captionLabel->setColor({ 174, 193, 214 });
                captionLabel->setAnchorPoint({ 0.5f, 0.5f });
                captionLabel->setPosition({ 49.f, 36.f });
                card->addChild(captionLabel);
            }

            valueLabel = makeLabel("--", "bigFont.fnt", 0.70f);
            if (valueLabel) {
                valueLabel->setColor({ 250, 252, 255 });
                valueLabel->setAnchorPoint({ 0.5f, 0.5f });
                valueLabel->setPosition({ 49.f, 14.f });
                card->addChild(valueLabel);
            }

            m_mainLayer->addChildAtPosition(card, Anchor::Center, ccp(x, -9.f));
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

            // Keep the standard Geometry Dash popup frame. The layout is
            // intentionally compact: clear text, consistent spacing, and
            // small color accents instead of extra panels and ornaments.
            auto* subtitle = makeLabel("LEVEL SESSION", "bigFont.fnt", 0.37f);
            if (subtitle) {
                subtitle->setColor({ 126, 190, 221 });
                m_mainLayer->addChildAtPosition(subtitle, Anchor::Center, ccp(0.f, 104.f));
            }

            auto* currentCaption = makeLabel("CURRENT PROGRESS", "bigFont.fnt", 0.38f);
            if (currentCaption) {
                currentCaption->setColor({ 169, 190, 211 });
                m_mainLayer->addChildAtPosition(currentCaption, Anchor::Center, ccp(0.f, 77.f));
            }

            m_currentValue = makeLabel("0%", "bigFont.fnt", 1.08f);
            if (m_currentValue) {
                m_currentValue->setColor({ 255, 255, 255 });
                m_mainLayer->addChildAtPosition(m_currentValue, Anchor::Center, ccp(0.f, 50.f));
            }

            // Keep the stat row slightly left of center, as requested.
            addStatCard(-121.f, "BEST", { 255, 195, 91, 255 }, m_bestValue);
            addStatCard(-25.f, "DEATHS", { 255, 111, 133, 255 }, m_deathsValue);
            addStatCard(71.f, "ATTEMPT", { 87, 214, 174, 255 }, m_attemptValue);

            addRule(-44.f, 310.f, { 71, 112, 145, 170 });
            auto* historyTitle = makeLabel("RECENT DEATHS  /  NEWEST FIRST", "bigFont.fnt", 0.34f);
            if (historyTitle) {
                historyTitle->setColor({ 168, 190, 211 });
                m_mainLayer->addChildAtPosition(historyTitle, Anchor::Center, ccp(0.f, -57.f));
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                auto* cell = CCLayerColor::create({ 31, 44, 63, 255 }, 44.f, 27.f);
                if (!cell) continue;
                cell->setAnchorPoint({ 0.5f, 0.5f });

                auto* topLine = CCLayerColor::create({ 68, 129, 163, 210 }, 44.f, 1.f);
                if (topLine) {
                    topLine->setPosition({ 0.f, 26.f });
                    cell->addChild(topLine);
                }

                auto* label = makeLabel("--", "bigFont.fnt", 0.42f);
                if (label) {
                    label->setAnchorPoint({ 0.5f, 0.5f });
                    label->setPosition({ 22.f, 13.5f });
                    cell->addChild(label);
                    m_recentLabels[i] = label;
                }

                const float x = -132.5f + 53.f * static_cast<float>(i);
                m_mainLayer->addChildAtPosition(cell, Anchor::Center, ccp(x, -84.f));
            }

            auto* menu = CCMenu::create();
            if (!menu) return false;
            menu->setPosition({ 0.f, 0.f });

            auto* resetSprite = ButtonSprite::create("RESET SESSION", 0.56f);
            auto* resetButton = CCMenuItemSpriteExtra::create(
                resetSprite, this, menu_selector(RunMemoryPopup::onResetSession)
            );
            if (resetButton) {
                resetButton->setPosition({ -88.f, -132.f });
                menu->addChild(resetButton);
            }

            auto* doneSprite = ButtonSprite::create("DONE", 0.66f);
            auto* doneButton = CCMenuItemSpriteExtra::create(
                doneSprite, this, menu_selector(RunMemoryPopup::onDone)
            );
            if (doneButton) {
                doneButton->setPosition({ 91.f, -132.f });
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
