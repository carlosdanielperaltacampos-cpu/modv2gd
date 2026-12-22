#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    class RunMemoryOverlay : public CCLayer {
        CCLabelBMFont* m_summary = nullptr;
        CCLabelBMFont* m_recent = nullptr;

    public:
        static RunMemoryOverlay* create() {
            auto* ret = new RunMemoryOverlay();
            if (ret && ret->init()) {
                ret->autorelease();
                return ret;
            }
            CC_SAFE_DELETE(ret);
            return nullptr;
        }

        bool init() {
            if (!CCLayer::init()) return false;

            constexpr float width = 340.f;
            constexpr float height = 48.f;

            auto* background = CCLayerColor::create({ 5, 10, 22, 190 }, width, height);
            if (background) this->addChild(background, -1);

            auto* accent = CCLayerColor::create({ 72, 205, 255, 255 }, 3.f, height);
            if (accent) this->addChild(accent, 0);

            m_summary = CCLabelBMFont::create("RUN MEMORY  |  RUN 1  |  NOW 0%  |  BEST 0%", "chatFont.fnt");
            if (m_summary) {
                m_summary->setAnchorPoint({ 0.f, 0.5f });
                m_summary->setPosition({ 11.f, 32.f });
                m_summary->setScale(0.52f);
                this->addChild(m_summary, 1);
            }

            m_recent = CCLabelBMFont::create("DEATHS 0  |  LAST: --", "chatFont.fnt");
            if (m_recent) {
                m_recent->setAnchorPoint({ 0.f, 0.5f });
                m_recent->setPosition({ 11.f, 13.f });
                m_recent->setScale(0.48f);
                this->addChild(m_recent, 1);
            }

            this->setContentSize({ width, height });
            this->setAnchorPoint({ 0.f, 1.f });

            auto win = CCDirector::get()->getWinSize();
            this->setPosition({ 12.f, win.height - 88.f });
            this->setScale(0.9f);
            return true;
        }

        void setStats(float current, float best, int deaths, std::vector<int> const& recent) {
            auto currentInt = static_cast<int>(std::lround(std::clamp(current, 0.f, 100.f)));
            auto bestInt = static_cast<int>(std::lround(std::clamp(best, 0.f, 100.f)));

            if (m_summary) {
                char buffer[160];
                std::snprintf(
                    buffer, sizeof(buffer),
                    "RUN MEMORY  |  RUN %d  |  NOW %d%%  |  BEST %d%%",
                    deaths + 1, currentInt, bestInt
                );
                m_summary->setString(buffer);
            }

            if (m_recent) {
                std::string line = "DEATHS " + std::to_string(deaths) + "  |  LAST:";
                if (recent.empty()) {
                    line += " --";
                } else {
                    // Show the newest death first so the latest result is easiest to read.
                    for (auto it = recent.rbegin(); it != recent.rend(); ++it) {
                        line += "  " + std::to_string(*it) + "%";
                    }
                }
                m_recent->setString(line.c_str());
            }
        }
    };
}

class $modify(RunMemoryPlayLayer, PlayLayer) {
    struct Fields {
        RunMemoryOverlay* overlay = nullptr;
        float bestPercent = 0.f;
        float duplicateDeathGuard = 0.f;
        int deathCount = 0;
        std::vector<int> recentDeaths;
    };

    void ensureOverlay() {
        if (m_fields->overlay) return;

        auto* scene = CCDirector::get()->getRunningScene();
        if (!scene) return;

        auto* overlay = RunMemoryOverlay::create();
        if (!overlay) return;

        scene->addChild(overlay, 100000);
        m_fields->overlay = overlay;
    }

    void refreshOverlay(float currentPercent) {
        if (m_fields->overlay) {
            m_fields->overlay->setStats(
                currentPercent,
                m_fields->bestPercent,
                m_fields->deathCount,
                m_fields->recentDeaths
            );
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        ensureOverlay();

        m_fields->duplicateDeathGuard = std::max(0.f, m_fields->duplicateDeathGuard - dt);

        auto current = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
        m_fields->bestPercent = std::max(m_fields->bestPercent, current);
        refreshOverlay(current);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        ensureOverlay();

        // Dual mode can report both players' deaths in the same instant.
        // Count that as one run death rather than duplicating the marker.
        if (m_fields->duplicateDeathGuard <= 0.f) {
            auto percent = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
            auto marker = static_cast<int>(std::lround(percent));

            ++m_fields->deathCount;
            m_fields->recentDeaths.push_back(marker);

            // Keep memory bounded and the HUD readable.
            if (m_fields->recentDeaths.size() > 6) {
                m_fields->recentDeaths.erase(m_fields->recentDeaths.begin());
            }

            m_fields->duplicateDeathGuard = 0.20f;
            refreshOverlay(percent);
        }

        PlayLayer::destroyPlayer(player, object);
    }

    void onExit() {
        if (m_fields->overlay) {
            m_fields->overlay->removeFromParentAndCleanup(true);
            m_fields->overlay = nullptr;
        }
        PlayLayer::onExit();
    }
};

$on_mod(Loaded) {
    log::info("RunMemory loaded. Tracking session progress and death percentages.");
}
