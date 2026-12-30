#pragma once
#include <Geode/binding/PauseLayer.hpp>
#include "state.hpp"
#include "widgets.hpp"
#include <algorithm>

namespace cryo {
    inline void restart() {
        auto play = PlayLayer::get();
        if (!play) return;
        if (auto pause = CCScene::get()->getChildByType<PauseLayer>(0)) {
            pause->onRestartFull(nullptr);
        }
        else {
            play->resetLevelFromStart();
        }
    }
}

class CryoMenu : public Popup {
protected:
    CCNode* m_root = nullptr;
    CCNode* m_content = nullptr;
    CCPoint m_home;
    CCPoint m_offset;
    CCPoint m_last;
    float m_zoom = 1.f;
    int m_tab = 0;
    bool m_confirm = false;
    bool m_dragging = false;

    bool init() override {
        if (!Popup::init(340.f, 230.f, "square02b_001.png")) return false;
        this->setOpacity(110);
        m_bgSprite->setVisible(false);
        m_closeBtn->setPosition(ccp(-2000.f, -2000.f));

        auto win = CCDirector::get()->getWinSize();
        m_zoom = std::min(1.3f, (win.height - 14.f) / 230.f);
        m_root = ui::holder({340, 230});
        m_root->setPosition(ccp(170, 115));
        m_root->setScale(m_zoom);
        m_mainLayer->addChild(m_root);

        auto glow = ui::canvas();
        for (int i = 4; i > 0; i--) {
            float g = i * 1.5f;
            ui::rounded(glow, {-g, -g, 340 + g * 2, 230 + g * 2}, 14 + g, ui::ice(0.035f));
        }
        m_root->addChild(glow);
        m_root->addChild(ui::box({340, 230}, 14.f, ui::bg(), ui::ice(0.55f)));

        m_home = m_mainLayer->getPosition();
        m_offset = ccp(cryo::saved("px", 0), cryo::saved("py", 0));
        this->place();
        this->rebuild();
        return true;
    }

    void place() {
        auto win = CCDirector::get()->getWinSize();
        float x = std::max(0.f, (win.width - 340.f * m_zoom) / 2);
        float y = std::max(0.f, (win.height - 230.f * m_zoom) / 2);
        m_offset.x = std::clamp(m_offset.x, -x, x);
        m_offset.y = std::clamp(m_offset.y, -y, y);
        m_mainLayer->setPosition(m_home + m_offset);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto local = m_root->convertToNodeSpace(touch->getLocation());
        m_dragging = local.x >= 0 && local.x <= 340 && local.y >= 192 && local.y <= 230;
        m_last = touch->getLocation();
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_dragging) return;
        m_offset = m_offset + (touch->getLocation() - m_last);
        m_last = touch->getLocation();
        this->place();
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_dragging) return;
        m_dragging = false;
        Mod::get()->setSavedValue<double>("px", m_offset.x);
        Mod::get()->setSavedValue<double>("py", m_offset.y);
    }

    void ccTouchCancelled(CCTouch* touch, CCEvent* event) override {
        this->ccTouchEnded(touch, event);
    }

    void button(CCNode* node, CCPoint pos, geode::Function<void()> action) {
        auto item = Button::createWithNode(node, [action = std::move(action)](auto*) mutable { action(); });
        item->setPosition(pos);
        m_content->addChild(item);
    }

    void text(std::string const& value, float scale, ccColor3B color, CCPoint pos, bool bold = false) {
        auto node = ui::label(value, scale, color, pos, bold);
        node->setAnchorPoint({0.f, 0.5f});
        m_content->addChild(node);
    }

    void card(CCRect r) {
        auto node = ui::box(r.size, 9.f, ui::card(), ui::edge());
        node->setPosition(r.origin);
        m_content->addChild(node);
    }

    void refresh() {
        queueInMainThread([self = Ref<CryoMenu>(this)] {
            self->rebuild();
        });
    }

    void start(cryo::Mode mode) {
        if (mode == cryo::Mode::Record) {
            cryo::inputs.clear();
        }
        else {
            if (cryo::inputs.empty()) cryo::load();
            if (cryo::inputs.empty()) {
                cryo::notify("No macro saved yet");
                this->refresh();
                return;
            }
            cryo::tainted = true;
        }
        cryo::mode = mode;
        cryo::waiting = true;
        cryo::index = 0;

        if (!PlayLayer::get()) {
            cryo::notify("Ready - enter a level");
            this->refresh();
            return;
        }
        queueInMainThread([self = Ref<CryoMenu>(this)] {
            self->onClose(nullptr);
            cryo::restart();
        });
    }

    void stop() {
        if (cryo::mode == cryo::Mode::Record) cryo::save();
        else cryo::notify("Stopped");
        cryo::mode = cryo::Mode::Idle;
        cryo::waiting = false;
        this->refresh();
    }

    void setSafe(bool value) {
        cryo::safeMode = value;
        Mod::get()->setSavedValue<bool>("safe", value);
        m_confirm = false;
        this->refresh();
    }

    void rebuild() {
        if (m_content) m_content->removeFromParent();
        m_content = CCNode::create();
        m_root->addChild(m_content);

        auto icon = ui::crystal(20);
        icon->setPosition(ccp(22, 210));
        m_content->addChild(icon);
        this->text("CRYO", 1.25f, ui::snow, {38, 210}, true);
        this->text("v1.0", 0.7f, ui::muted, {96, 209});

        std::string status = cryo::mode == cryo::Mode::Idle ? "IDLE"
            : cryo::waiting ? "ARMED"
            : cryo::mode == cryo::Mode::Record ? "REC" : "PLAY";
        auto chip = ui::box({48, 18}, 9.f, ui::card(), ui::edge());
        chip->setPosition(ccp(245, 201));
        m_content->addChild(chip);
        m_content->addChild(ui::label(status, 0.65f, ui::accent, {269, 210}, true));
        this->button(ui::pill("X", {22, 22}, false), {317, 210}, [this] {
            queueInMainThread([self = Ref<CryoMenu>(this)] {
                self->onClose(nullptr);
            });
        });

        if (m_confirm) {
            this->card({20, 40, 300, 140});
            m_content->addChild(ui::label("Disable Safe Mode?", 1.1f, ui::accent, {170, 152}, true));
            m_content->addChild(ui::label("Be careful, it's your fault if you get banned.", 0.75f, ui::snow, {170, 115}));
            this->button(ui::pill("Cancel", {110, 28}, false), {108, 70}, [this] {
                m_confirm = false;
                this->refresh();
            });
            this->button(ui::pill("Disable", {110, 28}, true), {232, 70}, [this] {
                this->setSafe(false);
            });
            return;
        }

        char const* tabs[] = {"Replay", "Tools", "Visuals"};
        for (int i = 0; i < 3; i++) {
            this->button(ui::pill(tabs[i], {100, 22}, m_tab == i), ccp(64.f + i * 106.f, 180.f), [this, i] {
                m_tab = i;
                this->refresh();
            });
        }

        if (m_tab != 0) {
            this->card({14, 30, 312, 130});
            std::string soon = m_tab == 1 ? "Frame stepper arrives in v1.2" : "Visual options arrive in v1.1";
            m_content->addChild(ui::label(soon, 0.85f, ui::muted, {170, 95}));
            return;
        }

        this->button(ui::pill("Record", {100, 28}, cryo::mode == cryo::Mode::Record), {64, 148}, [this] {
            this->start(cryo::Mode::Record);
        });
        this->button(ui::pill("Play", {100, 28}, cryo::mode == cryo::Mode::Play), {170, 148}, [this] {
            this->start(cryo::Mode::Play);
        });
        this->button(ui::pill("Stop / Save", {100, 28}, false), {276, 148}, [this] {
            this->stop();
        });

        this->card({14, 58, 312, 68});
        this->text("Practice stitching", 0.9f, ui::snow, {26, 109});
        this->button(ui::toggle(cryo::stitching), {297, 109}, [this] {
            cryo::stitching = !cryo::stitching;
            Mod::get()->setSavedValue<bool>("stitching", cryo::stitching);
            this->refresh();
        });
        this->text("Safe mode", 0.9f, ui::snow, {26, 75});
        this->button(ui::toggle(cryo::safeMode), {297, 75}, [this] {
            if (!cryo::safeMode) {
                this->setSafe(true);
                return;
            }
            m_confirm = true;
            this->refresh();
        });

        this->card({14, 24, 312, 28});
        this->text("Speedhack", 0.9f, ui::snow, {26, 38});
        auto field = ui::box({70, 20}, 6.f, ui::bg(), ui::edge());
        field->setPosition(ccp(244, 28));
        m_content->addChild(field);

        std::string font = "ui.fnt"_spr;
        auto input = TextInput::create(70.f, "1.0", font);
        input->hideBG();
        input->setCommonFilter(CommonFilter::UFloat);
        input->setString(fmt::format("{}", cryo::speed));
        input->setPosition(ccp(279, 38));
        input->setScale(0.75f);
        input->setCallback([](std::string const& value) {
            auto parsed = utils::numFromString<float>(value);
            if (!parsed) return;
            float speed = parsed.unwrap();
            if (speed <= 0.f) return;
            cryo::speed = speed;
            Mod::get()->setSavedValue<double>("speed", speed);
        });
        m_content->addChild(input);

        auto info = fmt::format("{} inputs  |  240 TPS", cryo::inputs.size());
        m_content->addChild(ui::label(info, 0.65f, ui::muted, {170, 12}));
    }

public:
    static CryoMenu* create() {
        auto ret = new CryoMenu();
        if (ret->init()) {
            ret->autorelease();
            cryo::menuOpen = true;
            return ret;
        }
        delete ret;
        return nullptr;
    }

    ~CryoMenu() {
        cryo::menuOpen = false;
    }
};
