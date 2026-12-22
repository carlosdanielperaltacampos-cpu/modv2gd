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
        CCLayerColor* m_progressFill = nullptr;
        std::array<CCLabelBMFont*, 6> m_recentLabels{};

        CCLabelBMFont* makeLabel(char const* text, char const* font, float scale) {
            auto* label = CCLabelBMFont::create(text, font);
            if (!label) return nullptr;
            label->setScale(scale);
            return label;
        }

        void addStatCard(float x, char const* caption, ccColor4B accent, CCLabelBMFont*& valueLabel) {
            auto* card = CCLayerColor::create({ 19, 35, 57, 245 }, 104.f, 58.f);
            if (!card) return;
            card->setAnchorPoint({ 0.5f, 0.5f });

            auto* stripe = CCLayerColor::create(accent, 3.f, 58.f);
            if (stripe) {
                stripe->setPosition({ 0.f, 0.f });
                card->addChild(stripe);
            }

            auto* captionLabel = makeLabel(caption, "chatFont.fnt", 0.39f);
            if (captionLabel) {
                captionLabel->setColor({ 166, 193, 220 });
                captionLabel->setPosition({ 56.f, 43.f });
                card->addChild(captionLabel);
            }

            valueLabel = makeLabel("--", "bigFont.fnt", 0.76f);
            if (valueLabel) {
                valueLabel->setColor({ 255, 255, 255 });
                valueLabel->setPosition({ 56.f, 20.f });
                card->addChild(valueLabel);
            }
            m_mainLayer->addChildAtPosition(card, Anchor::Center, ccp(x, 3.f));
        }

        void refreshStats() {
            auto const& data = session();
            auto const current = std::clamp(data.currentPercent, 0.f, 100.f);

            if (m_currentValue) {
                auto value = std::to_string(static_cast<int>(std::lround(current))) + "%";
                m_currentValue->setString(value.c_str());
            }
            if (m_progressFill) {
                m_progressFill->setScaleX(current / 100.f);
            }
            if (m_bestValue) {
                auto value = std::to_string(static_cast<int>(std::lround(data.bestPercent))) + "%";
                m_bestValue->setString(value.c_str());
            }
            if (m_deathsValue) {
                m_deathsValue->setString(std::to_string(data.deaths).c_str());
            }
            if (m_attemptValue) {
                auto value = "ATTEMPT " + std::to_string(data.deaths + 1);
                m_attemptValue->setString(value.c_str());
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                if (!m_recentLabels[i]) continue;
                auto const count = data.recentDeaths.size();
                if (i < count) {
                    auto const marker = data.recentDeaths[count - 1 - i];
                    auto value = std::to_string(marker) + "%";
                    m_recentLabels[i]->setString(value.c_str());
                    m_recentLabels[i]->setColor({ 255, 218, 119 });
                } else {
                    m_recentLabels[i]->setString("--");
                    m_recentLabels[i]->setColor({ 116, 143, 170 });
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
            if (!Popup::init(390.f, 286.f, "GJ_square01.png")) return false;

            this->setID("nerxzuz.runmemory/popup");
            this->setTitle("RUN MEMORY");

            auto* eyebrow = makeLabel("SESSION OVERVIEW", "chatFont.fnt", 0.46f);
            if (eyebrow) {
                eyebrow->setColor({ 129, 190, 235 });
                m_mainLayer->addChildAtPosition(eyebrow, Anchor::Center, ccp(0.f, 105.f));
            }

            auto* currentCaption = makeLabel("CURRENT PROGRESS", "chatFont.fnt", 0.40f);
            if (currentCaption) {
                currentCaption->setColor({ 168, 190, 215 });
                m_mainLayer->addChildAtPosition(currentCaption, Anchor::Center, ccp(0.f, 79.f));
            }

            m_currentValue = makeLabel("0%", "bigFont.fnt", 1.02f);
            if (m_currentValue) {
                m_currentValue->setColor({ 255, 255, 255 });
                m_mainLayer->addChildAtPosition(m_currentValue, Anchor::Center, ccp(0.f, 55.f));
            }

            auto* progressBase = CCLayerColor::create({ 35, 57, 79, 255 }, 286.f, 10.f);
            if (progressBase) {
                progressBase->setAnchorPoint({ 0.f, 0.5f });
                progressBase->setPosition({ -143.f, 37.f });
                m_mainLayer->addChild(progressBase);
            }

            m_progressFill = CCLayerColor::create({ 62, 196, 255, 255 }, 286.f, 10.f);
            if (m_progressFill) {
                m_progressFill->setAnchorPoint({ 0.f, 0.5f });
                m_progressFill->setPosition({ -143.f, 37.f });
                m_progressFill->setScaleX(0.f);
                m_mainLayer->addChild(m_progressFill);
            }

            addStatCard(-112.f, "PERSONAL BEST", { 255, 194, 82, 255 }, m_bestValue);
            addStatCard(0.f, "DEATHS", { 255, 105, 132, 255 }, m_deathsValue);
            addStatCard(112.f, "RUN STATUS", { 91, 214, 167, 255 }, m_attemptValue);

            auto* historyTitle = makeLabel("RECENT DEATHS  /  NEWEST FIRST", "chatFont.fnt", 0.42f);
            if (historyTitle) {
                historyTitle->setColor({ 164, 190, 216 });
                m_mainLayer->addChildAtPosition(historyTitle, Anchor::Center, ccp(0.f, -39.f));
            }

            for (std::size_t i = 0; i < m_recentLabels.size(); ++i) {
                auto* cell = CCLayerColor::create({ 25, 47, 70, 245 }, 43.f, 27.f);
                if (!cell) continue;
                cell->setAnchorPoint({ 0.5f, 0.5f });
                auto* label = makeLabel("--", "bigFont.fnt", 0.48f);
                if (label) {
                    label->setPosition({ 21.5f, 13.5f });
                    cell->addChild(label);
                    m_recentLabels[i] = label;
                }
                const float x = -145.f + 49.f * static_cast<float>(i) + 21.5f;
                m_mainLayer->addChildAtPosition(cell, Anchor::Center, ccp(x, -66.f));
            }

            auto* hint = makeLabel("TRACK YOUR RUN. BEAT YOUR BEST.", "chatFont.fnt", 0.36f);
            if (hint) {
                hint->setColor({ 112, 145, 175 });
                m_mainLayer->addChildAtPosition(hint, Anchor::Center, ccp(0.f, -91.f));
            }

            auto* menu = CCMenu::create();
            if (!menu) return false;
            menu->setPosition({ 0.f, 0.f });

            auto* resetSprite = ButtonSprite::create("RESET SESSION", 0.56f);
            auto* resetButton = CCMenuItemSpriteExtra::create(
                resetSprite, this, menu_selector(RunMemoryPopup::onResetSession)
            );
            if (resetButton) {
                resetButton->setPosition({ -78.f, -119.f });
                menu->addChild(resetButton);
            }

            auto* doneSprite = ButtonSprite::create("DONE", 0.66f);
            auto* doneButton = CCMenuItemSpriteExtra::create(
                doneSprite, this, menu_selector(RunMemoryPopup::onDone)
            );
            if (doneButton) {
                doneButton->setPosition({ 83.f, -119.f });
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
