#pragma once
#include "state.hpp"
#include "widgets.hpp"

class CryoHud : public CCNode {
protected:
    CCNode* m_panel = nullptr;
    CCNode* m_lit[3] {};
    CCLabelBMFont* m_status = nullptr;
    CCLabelBMFont* m_log = nullptr;
    CCLabelBMFont* m_notice = nullptr;

    bool init() override {
        if (!CCNode::init()) return false;
        m_panel = CCNode::create();
        this->addChild(m_panel);

        m_status = ui::label("", 0.8f, ui::accent, ccp(0, -6), true);
        m_status->setAnchorPoint(ccp(0, 0.5f));
        m_panel->addChild(m_status);

        char const* names[] = {"L", "JUMP", "R"};
        for (int i = 0; i < 3; i++) {
            auto off = ui::pill(names[i], {40, 22}, false);
            auto on = ui::pill(names[i], {40, 22}, true);
            off->setPosition(ccp(20 + i * 44, -27));
            on->setPosition(ccp(20 + i * 44, -27));
            m_panel->addChild(off);
            m_panel->addChild(on);
            m_lit[i] = on;
        }

        m_log = ui::label("", 0.6f, ui::snow, ccp(0, -42), false);
        m_log->setAnchorPoint(ccp(0, 1));
        m_panel->addChild(m_log);

        m_notice = ui::label("", 0.9f, ui::accent, ccp(0, 0), true);
        this->addChild(m_notice);

        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        auto win = CCDirector::get()->getWinSize();
        bool inLevel = PlayLayer::get() != nullptr;
        m_panel->setPosition(ccp(8, win.height - 6));
        m_panel->setVisible(inLevel && !cryo::menuOpen);

        std::string status = "IDLE";
        if (cryo::mode != cryo::Mode::Idle && cryo::waiting) status = "ARMED - restart level";
        else if (cryo::mode == cryo::Mode::Record) status = fmt::format("REC  {} inputs", cryo::inputs.size());
        else if (cryo::mode == cryo::Mode::Play) status = fmt::format("PLAY  {}/{}", cryo::index, cryo::inputs.size());
        m_status->setString(status.c_str());

        m_lit[0]->setVisible(cryo::held[2]);
        m_lit[1]->setVisible(cryo::held[1]);
        m_lit[2]->setVisible(cryo::held[3]);

        std::string log;
        for (auto const& line : cryo::recent) log += line + "\n";
        m_log->setString(log.c_str());

        if (cryo::noticeTime > 0.f) cryo::noticeTime -= dt;
        m_notice->setVisible(cryo::noticeTime > 0.f);
        m_notice->setString(cryo::notice.c_str());
        m_notice->setPosition(ccp(win.width / 2, win.height - 14));
    }

public:
    static CryoHud* create() {
        auto ret = new CryoHud();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};
