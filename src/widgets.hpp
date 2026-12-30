#pragma once
#include <Geode/Geode.hpp>
#include <cmath>

using namespace geode::prelude;

namespace ui {
    inline ccColor4F rgba(int r, int g, int b, float a = 1.f) {
        return {r / 255.f, g / 255.f, b / 255.f, a};
    }

    inline ccColor4F bg() { return rgba(8, 12, 20); }
    inline ccColor4F card() { return rgba(15, 22, 35); }
    inline ccColor4F edge() { return rgba(38, 56, 79); }
    inline ccColor4F ice(float a = 1.f) { return rgba(125, 249, 255, a); }

    constexpr ccColor3B snow {248, 250, 252};
    constexpr ccColor3B muted {126, 145, 170};
    constexpr ccColor3B accent {125, 249, 255};
    constexpr ccColor3B dark {6, 11, 20};

    inline void rounded(CCDrawNode* draw, CCRect r, float radius, ccColor4F color) {
        std::vector<CCPoint> points;
        CCPoint centers[] = {
            {r.getMaxX() - radius, r.getMaxY() - radius},
            {r.getMinX() + radius, r.getMaxY() - radius},
            {r.getMinX() + radius, r.getMinY() + radius},
            {r.getMaxX() - radius, r.getMinY() + radius}
        };
        for (int corner = 0; corner < 4; corner++) {
            for (int step = 0; step <= 8; step++) {
                float angle = (corner * 90.f + step * 11.25f) * 0.01745329f;
                points.push_back({
                    centers[corner].x + std::cos(angle) * radius,
                    centers[corner].y + std::sin(angle) * radius
                });
            }
        }
        draw->drawPolygon(points.data(), points.size(), color, 0.f, color);
    }

    inline CCDrawNode* canvas() {
        auto draw = CCDrawNode::create();
        draw->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
        return draw;
    }

    inline CCDrawNode* box(CCSize size, float radius, ccColor4F fill, ccColor4F border) {
        auto draw = canvas();
        rounded(draw, {0, 0, size.width, size.height}, radius, border);
        rounded(draw, {0.6f, 0.6f, size.width - 1.2f, size.height - 1.2f}, radius - 0.6f, fill);
        return draw;
    }

    inline CCLabelBMFont* label(std::string const& text, float scale, ccColor3B color, CCPoint pos, bool bold = false) {
        std::string font = bold ? std::string("bold.fnt"_spr) : std::string("ui.fnt"_spr);
        auto node = CCLabelBMFont::create(text.c_str(), font.c_str());
        node->setScale(scale);
        node->setColor(color);
        node->setPosition(pos);
        return node;
    }

    inline CCNode* holder(CCSize size) {
        auto node = CCNode::create();
        node->setContentSize(size);
        node->setAnchorPoint({0.5f, 0.5f});
        return node;
    }

    inline CCNode* pill(std::string const& text, CCSize size, bool active) {
        auto node = holder(size);
        node->addChild(box(size, 7.f, active ? ice() : card(), active ? ice() : edge()));
        node->addChild(label(text, 0.85f, active ? dark : snow, {size.width / 2, size.height / 2}, true));
        return node;
    }

    inline CCNode* toggle(bool on) {
        auto node = holder({34, 18});
        node->addChild(box({34, 18}, 9.f, on ? ice() : card(), on ? ice() : edge()));
        auto knob = canvas();
        auto color = on ? bg() : rgba(126, 145, 170);
        rounded(knob, {on ? 19.f : 3.f, 3.f, 12.f, 12.f}, 6.f, color);
        node->addChild(knob);
        return node;
    }

    inline CCNode* crystal(float size) {
        auto node = holder({size, size});
        auto draw = canvas();
        float s = size;
        CCPoint outer[] = {{s * .5f, s}, {s * .2f, s * .48f}, {s * .28f, s * .12f}, {s * .5f, 0}, {s * .72f, s * .12f}, {s * .8f, s * .48f}};
        CCPoint inner[] = {{s * .5f, s * .72f}, {s * .34f, s * .34f}, {s * .5f, s * .1f}, {s * .66f, s * .34f}};
        draw->drawPolygon(outer, 6, ice(), 0.f, ice());
        draw->drawPolygon(inner, 4, rgba(230, 254, 255), 0.f, ice());
        node->addChild(draw);
        return node;
    }
}
