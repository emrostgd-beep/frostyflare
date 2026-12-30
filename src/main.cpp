#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace cryo {
    struct Input {
        unsigned int tick;
        int button;
        bool player1;
        bool down;
    };

    enum class Mode { Idle, Record, Play };

    std::vector<Input> inputs;
    Mode mode = Mode::Idle;
    size_t index = 0;
    bool waiting = false;
    bool injecting = false;
    bool tainted = false;
    bool stitching = true;
    bool safeMode = true;
    float speed = 1.f;
    bool menuOpen = false;

    constexpr ccColor3B frame {6, 11, 20};
    constexpr ccColor3B panel {38, 56, 79};
    constexpr ccColor3B ice {125, 249, 255};
    constexpr ccColor3B snow {248, 250, 252};

    bool blocked() {
        return safeMode && tainted;
    }

    auto path() {
        return Mod::get()->getSaveDir() / "last_run.cryo";
    }

    void save() {
        if (inputs.empty()) return;
        std::ostringstream out;
        for (auto const& i : inputs) {
            out << i.tick << ' ' << i.button << ' ' << i.player1 << ' ' << i.down << '\n';
        }
        if (!utils::file::writeString(path(), out.str())) {
            Notification::create("Could not save macro", NotificationIcon::Error)->show();
        }
    }

    void load() {
        auto data = utils::file::readString(path());
        if (!data) return;
        std::istringstream in(data.unwrap());
        Input i {};
        inputs.clear();
        while (in >> i.tick >> i.button >> i.player1 >> i.down) inputs.push_back(i);
    }

    CCNode* box(CCSize size, ccColor3B color, CCPoint pos) {
        auto node = NineSlice::create("square02b_001.png");
        node->setContentSize(size);
        node->setColor(color);
        node->setPosition(pos);
        return node;
    }

    CCLabelBMFont* label(char const* text, float scale, ccColor3B color, CCPoint pos) {
        auto node = CCLabelBMFont::create(text, "bigFont.fnt");
        node->setScale(scale);
        node->setColor(color);
        node->setPosition(pos);
        return node;
    }

    CCNode* pill(char const* text, CCSize size, bool active) {
        auto node = CCNode::create();
        node->setContentSize(size);
        node->setAnchorPoint({0.5f, 0.5f});
        CCPoint mid {size.width / 2, size.height / 2};
        node->addChild(box(size, active ? ice : frame, mid));
        node->addChild(label(text, 0.4f, active ? frame : snow, mid));
        return node;
    }
}

class CryoPopup : public Popup {
protected:
    CCNode* m_content = nullptr;
    int m_tab = 0;

    bool init() {
        if (!Popup::init(360.f, 260.f, "square02b_001.png")) return false;
        m_bgSprite->setColor(cryo::frame);
        m_mainLayer->addChild(cryo::box({346, 246}, cryo::panel, {180, 130}), -1);
        m_mainLayer->addChild(cryo::label("CRYO v1.0", 0.6f, cryo::snow, {180, 236}));
        this->rebuild();
        return true;
    }

    void add(char const* text, CCSize size, CCPoint pos, bool active, geode::Function<void()> action) {
        auto button = Button::createWithNode(
            cryo::pill(text, size, active),
            [action = std::move(action)](auto*) mutable { action(); }
        );
        button->setPosition(pos);
        m_content->addChild(button);
    }

    void text(char const* value, float scale, CCPoint pos) {
        auto node = cryo::label(value, scale, cryo::snow, pos);
        node->setAnchorPoint({0.f, 0.5f});
        m_content->addChild(node);
    }

    void start(cryo::Mode mode) {
        if (mode == cryo::Mode::Record) {
            cryo::inputs.clear();
        }
        else {
            if (cryo::inputs.empty()) cryo::load();
            if (cryo::inputs.empty()) {
                Notification::create("No macro saved yet", NotificationIcon::Warning)->show();
                return;
            }
            cryo::tainted = true;
        }
        cryo::mode = mode;
        cryo::waiting = true;
        cryo::index = 0;
        Notification::create("Restart or enter a level to begin", NotificationIcon::Info)->show();
        this->refresh();
    }

    void stop() {
        if (cryo::mode == cryo::Mode::Record) cryo::save();
        cryo::mode = cryo::Mode::Idle;
        cryo::waiting = false;
        this->refresh();
    }

    void setSafe(bool value) {
        cryo::safeMode = value;
        Mod::get()->setSavedValue<bool>("safe", value);
    }

    void toggleSafe() {
        if (!cryo::safeMode) {
            this->setSafe(true);
            this->refresh();
            return;
        }
        createQuickPopup(
            "Safe Mode",
            "Be careful, it's your fault if you get banned.",
            "Cancel", "Disable",
            [self = Ref<CryoPopup>(this)](auto*, bool confirmed) {
                if (!confirmed) return;
                self->setSafe(false);
                self->refresh();
            }
        );
    }

    void refresh() {
        queueInMainThread([self = Ref<CryoPopup>(this)] {
            self->rebuild();
        });
    }

    void rebuild() {
        if (m_content) m_content->removeFromParent();
        m_content = CCNode::create();
        m_mainLayer->addChild(m_content);

        char const* tabs[] = {"Replay", "Tools", "Visuals"};
        for (int i = 0; i < 3; i++) {
            this->add(tabs[i], {104, 24}, {70.f + i * 110.f, 207}, m_tab == i, [this, i] {
                m_tab = i;
                this->refresh();
            });
        }

        if (m_tab != 0) {
            m_content->addChild(cryo::label(
                m_tab == 1 ? "Frame stepper: v1.2" : "Input display: v1.1",
                0.45f, cryo::ice, {180, 110}
            ));
            return;
        }

        this->add("RECORD", {100, 30}, {70, 171}, cryo::mode == cryo::Mode::Record, [this] {
            this->start(cryo::Mode::Record);
        });
        this->add("PLAY", {100, 30}, {180, 171}, cryo::mode == cryo::Mode::Play, [this] {
            this->start(cryo::Mode::Play);
        });
        this->add("STOP / SAVE", {100, 30}, {290, 171}, false, [this] {
            this->stop();
        });

        this->text("Practice Stitching", 0.42f, {24, 131});
        this->add(cryo::stitching ? "ON" : "OFF", {56, 24}, {304, 131}, cryo::stitching, [this] {
            cryo::stitching = !cryo::stitching;
            Mod::get()->setSavedValue<bool>("stitching", cryo::stitching);
            this->refresh();
        });

        this->text("Safe Mode", 0.42f, {24, 99});
        this->add(cryo::safeMode ? "ON" : "OFF", {56, 24}, {304, 99}, cryo::safeMode, [this] {
            this->toggleSafe();
        });

        this->text("Speedhack", 0.42f, {24, 65});
        auto input = TextInput::create(90.f, "1.0");
        input->setCommonFilter(CommonFilter::UFloat);
        input->setString(fmt::format("{}", cryo::speed));
        input->setPosition({287, 65});
        input->setCallback([](std::string const& value) {
            auto parsed = utils::numFromString<float>(value);
            if (!parsed) return;
            float speed = parsed.unwrap();
            if (speed <= 0.f) return;
            cryo::speed = speed;
            Mod::get()->setSavedValue<double>("speed", speed);
        });
        m_content->addChild(input);

        char const* status = cryo::mode == cryo::Mode::Idle ? "IDLE"
            : cryo::waiting ? "ARMED"
            : cryo::mode == cryo::Mode::Record ? "REC" : "PLAY";
        auto info = fmt::format("{} - {} inputs - 240 TPS", status, cryo::inputs.size());
        m_content->addChild(cryo::label(info.c_str(), 0.35f, cryo::ice, {180, 28}));
    }

public:
    static CryoPopup* create() {
        auto ret = new CryoPopup();
        if (ret->init()) {
            ret->autorelease();
            cryo::menuOpen = true;
            return ret;
        }
        delete ret;
        return nullptr;
    }

    ~CryoPopup() {
        cryo::menuOpen = false;
    }
};

class CryoButton : public CCLayer {
protected:
    CCNode* m_icon = nullptr;
    CCPoint m_start;
    CCPoint m_origin;
    bool m_dragged = false;

    bool init() override {
        if (!CCLayer::init()) return false;
        m_icon = geode::createModLogo(Mod::get());
        m_icon->setScale(42.f / m_icon->getContentSize().width);
        m_icon->setAnchorPoint({0.5f, 0.5f});
        m_icon->setPosition({
            static_cast<float>(Mod::get()->getSavedValue<double>("x", 30.0)),
            static_cast<float>(Mod::get()->getSavedValue<double>("y", 260.0))
        });
        this->addChild(m_icon);
        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (cryo::menuOpen) return false;
        m_start = touch->getLocation();
        m_origin = m_icon->getPosition();
        m_dragged = false;
        return ccpDistance(m_start, m_origin) <= 24.f;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto delta = touch->getLocation() - m_start;
        if (ccpLength(delta) > 8.f) m_dragged = true;
        if (!m_dragged) return;
        auto win = CCDirector::get()->getWinSize();
        auto pos = m_origin + delta;
        m_icon->setPosition({
            std::clamp(pos.x, 21.f, win.width - 21.f),
            std::clamp(pos.y, 21.f, win.height - 21.f)
        });
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (m_dragged) {
            Mod::get()->setSavedValue<double>("x", m_icon->getPositionX());
            Mod::get()->setSavedValue<double>("y", m_icon->getPositionY());
            return;
        }
        if (auto play = PlayLayer::get()) {
            if (!play->m_isPaused) play->pauseGame(false);
        }
        CryoPopup::create()->show();
    }

public:
    static CryoButton* create() {
        auto ret = new CryoButton();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto overlay = OverlayManager::get();
        if (!overlay->getChildByID("cryo-button"_spr)) {
            auto button = CryoButton::create();
            button->setID("cryo-button"_spr);
            overlay->addChild(button);
        }
        return true;
    }
};

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this && !cryo::waiting) {
            if (cryo::mode == cryo::Mode::Play && !cryo::injecting) return;
            if (cryo::mode == cryo::Mode::Record) {
                cryo::inputs.push_back({m_gameState.m_currentProgress, button, isPlayer1, down});
            }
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
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        size_t before = cryo::inputs.size();
        PlayLayer::resetLevel();
        unsigned int tick = m_gameState.m_currentProgress;

        if (tick == 0) {
            cryo::waiting = false;
            cryo::tainted = cryo::mode == cryo::Mode::Play;
        }

        if (cryo::mode == cryo::Mode::Play) {
            auto next = std::ranges::lower_bound(cryo::inputs, tick, {}, &cryo::Input::tick);
            cryo::index = next - cryo::inputs.begin();
            return;
        }

        if (cryo::mode != cryo::Mode::Record || cryo::waiting) return;

        auto begin = cryo::inputs.begin();
        std::vector<cryo::Input> fresh(begin + std::min(before, cryo::inputs.size()), cryo::inputs.end());
        cryo::inputs.resize(std::min(before, cryo::inputs.size()));

        if (!cryo::stitching && tick > 0) {
            cryo::inputs.clear();
            cryo::waiting = true;
            return;
        }

        std::erase_if(cryo::inputs, [tick](cryo::Input const& i) { return i.tick >= tick; });

        std::map<std::pair<int, bool>, bool> held;
        for (auto const& i : cryo::inputs) held[{i.button, i.player1}] = i.down;
        for (auto const& [key, down] : held) {
            if (down) cryo::inputs.push_back({tick, key.first, key.second, false});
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
        if (cryo::mode == cryo::Mode::Record) cryo::save();
        cryo::mode = cryo::Mode::Idle;
        cryo::waiting = false;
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
        if (play && !play->m_isPaused) dt *= cryo::speed;
        CCScheduler::update(dt);
    }
};

$on_mod(Loaded) {
    cryo::stitching = Mod::get()->getSavedValue<bool>("stitching", true);
    cryo::safeMode = Mod::get()->getSavedValue<bool>("safe", true);
    cryo::speed = static_cast<float>(Mod::get()->getSavedValue<double>("speed", 1.0));
}
