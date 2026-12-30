#pragma once
#include "menu.hpp"

class CryoButton : public CCLayer {
protected:
    CCNode* m_icon = nullptr;
    CCPoint m_target;
    CCPoint m_grab;
    CCPoint m_start;
    bool m_dragged = false;

    bool init() override {
        if (!CCLayer::init()) return false;
        m_icon = ui::holder({50, 50});
        m_icon->addChild(ui::box({50, 50}, 14.f, ui::bg(), ui::ice(0.7f)));
        auto crystal = ui::crystal(32);
        crystal->setPosition(ccp(25, 25));
        m_icon->addChild(crystal);
        m_target = ccp(cryo::saved("x", 34), cryo::saved("y", 150));
        m_icon->setPosition(m_target);
        this->addChild(m_icon);
        this->setTouchEnabled(true);
        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        CCPoint pos = m_icon->getPosition();
        float blend = std::min(1.f, 1.f - std::exp(-35.f * dt));
        m_icon->setPosition(pos + (m_target - pos) * blend);
    }

    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(this, -500, true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (cryo::menuOpen) return false;
        m_start = touch->getLocation();
        if (ccpDistance(m_start, m_icon->getPosition()) > 32.f) return false;
        m_grab = m_icon->getPosition() - m_start;
        m_dragged = false;
        m_icon->setScale(1.1f);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        CCPoint point = touch->getLocation();
        if (ccpDistance(point, m_start) > 4.f) m_dragged = true;
        if (!m_dragged) return;
        auto win = CCDirector::get()->getWinSize();
        CCPoint pos = point + m_grab;
        m_target = ccp(
            std::clamp(pos.x, 27.f, win.width - 27.f),
            std::clamp(pos.y, 27.f, win.height - 27.f)
        );
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_icon->setScale(1.f);
        if (m_dragged) {
            Mod::get()->setSavedValue<double>("x", m_target.x);
            Mod::get()->setSavedValue<double>("y", m_target.y);
            return;
        }
        if (auto play = PlayLayer::get()) {
            if (!play->m_isPaused) play->pauseGame(false);
        }
        CryoMenu::create()->show();
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_icon->setScale(1.f);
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
