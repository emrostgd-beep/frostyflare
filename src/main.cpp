#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <algorithm>
#include "button.hpp"
#include "hud.hpp"

using namespace geode::prelude;

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto overlay = OverlayManager::get();
        if (!overlay->getChildByID("cryo-button"_spr)) {
            auto hud = CryoHud::create();
            hud->setID("cryo-hud"_spr);
            overlay->addChild(hud);
            auto button = CryoButton::create();
            button->setID("cryo-button"_spr);
            overlay->addChild(button);
        }
        return true;
    }
};

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this) {
            auto tick = m_gameState.m_currentProgress;
            if (cryo::mode == cryo::Mode::Play && !cryo::waiting && !cryo::injecting) return;
            if (cryo::mode == cryo::Mode::Record && !cryo::waiting) {
                cryo::inputs.push_back({tick, button, isPlayer1, down});
            }
            cryo::press(tick, button, isPlayer1, down);
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) != this) return;
        if (cryo::mode != cryo::Mode::Play || cryo::waiting) return;
        cryo::tainted = true;
        cryo::injecting = true;
        while (cryo::index < cryo::inputs.size() && cryo::inputs[cryo::index].tick <= m_gameState.m_currentProgress) {
            auto input = cryo::inputs[cryo::index++];
            this->handleButton(input.down, input.button, input.player1);
        }
        cryo::injecting = false;
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        cryo::tainted = false;
        cryo::clearHeld();
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        cryo::clearHeld();
        size_t before = cryo::inputs.size();
        PlayLayer::resetLevel();
        unsigned int tick = m_gameState.m_currentProgress;
        bool fromStart = !m_isPracticeMode || tick <= 1;

        if (fromStart) {
            if (cryo::waiting) {
                cryo::notify(cryo::mode == cryo::Mode::Play ? "Playback started" : "Recording started");
            }
            cryo::waiting = false;
            cryo::tainted = cryo::mode == cryo::Mode::Play;
        }

        if (cryo::mode == cryo::Mode::Play) {
            auto next = std::ranges::lower_bound(cryo::inputs, tick, {}, &cryo::Input::tick);
            cryo::index = next - cryo::inputs.begin();
            return;
        }

        if (cryo::mode != cryo::Mode::Record || cryo::waiting) return;

        auto split = std::min(before, cryo::inputs.size());
        std::vector<cryo::Input> fresh(cryo::inputs.begin() + split, cryo::inputs.end());
        cryo::inputs.resize(split);

        if (!m_isPracticeMode) {
            cryo::inputs = fresh;
            return;
        }

        if (!cryo::stitching && tick > 1) {
            cryo::inputs.clear();
            cryo::waiting = true;
            cryo::notify("Restart from the beginning to record");
            return;
        }

        std::erase_if(cryo::inputs, [tick](cryo::Input const& i) { return i.tick >= tick; });

        std::map<std::pair<int, bool>, bool> down;
        for (auto const& i : cryo::inputs) down[{i.button, i.player1}] = i.down;
        for (auto const& [key, pressed] : down) {
            if (pressed) cryo::inputs.push_back({tick, key.first, key.second, false});
        }
        cryo::inputs.insert(cryo::inputs.end(), fresh.begin(), fresh.end());
    }

    void levelComplete() {
        if (cryo::mode == cryo::Mode::Record && !cryo::waiting) {
            cryo::save();
            cryo::mode = cryo::Mode::Idle;
        }
        bool testMode = m_isTestMode;
        if (cryo::blocked()) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = testMode;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        bool testMode = m_isTestMode;
        if (cryo::blocked()) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = testMode;
    }

    void onQuit() {
        if (cryo::mode == cryo::Mode::Record && !cryo::waiting) cryo::save();
        cryo::mode = cryo::Mode::Idle;
        cryo::waiting = false;
        cryo::clearHeld();
        PlayLayer::onQuit();
        cryo::tainted = false;
    }
};

class $modify(GameStatsManager) {
    void incrementStat(char const* key, int amount) {
        if (cryo::blocked() && PlayLayer::get()) return;
        GameStatsManager::incrementStat(key, amount);
    }
};

class $modify(CCScheduler) {
    void update(float dt) {
        auto play = PlayLayer::get();
        float rate = play && !play->m_isPaused ? cryo::speed : 1.f;

        static float applied = 1.f;
        if (rate != 1.f || applied != 1.f) {
            FMOD::ChannelGroup* master = nullptr;
            auto engine = FMODAudioEngine::sharedEngine();
            if (engine->m_system->getMasterChannelGroup(&master) == FMOD_OK && master) {
                master->setPitch(rate);
                applied = rate;
            }
        }

        CCScheduler::update(dt * rate);
    }
};

$on_mod(Loaded) {
    cryo::stitching = Mod::get()->getSavedValue<bool>("stitching", true);
    cryo::safeMode = Mod::get()->getSavedValue<bool>("safe", true);
    cryo::speed = cryo::saved("speed", 1.0);
}
