#pragma once
#include <Geode/Geode.hpp>
#include <deque>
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

    inline std::vector<Input> inputs;
    inline std::deque<std::string> recent;
    inline bool held[4] {};
    inline std::string notice;
    inline float noticeTime = 0.f;
    inline Mode mode = Mode::Idle;
    inline size_t index = 0;
    inline bool waiting = false;
    inline bool injecting = false;
    inline bool tainted = false;
    inline bool stitching = true;
    inline bool safeMode = true;
    inline float speed = 1.f;
    inline bool menuOpen = false;

    inline bool blocked() {
        return safeMode && tainted;
    }

    inline void notify(std::string text) {
        notice = std::move(text);
        noticeTime = 2.5f;
    }

    inline void clearHeld() {
        for (auto& key : held) key = false;
        recent.clear();
    }

    inline void press(unsigned int tick, int button, bool player1, bool down) {
        if (button < 1 || button > 3) return;
        held[button] = down;
        char const* names[] = {"", "Jump", "Left", "Right"};
        recent.push_front(fmt::format("{}  P{}  {} {}", tick, player1 ? 1 : 2, names[button], down ? "down" : "up"));
        if (recent.size() > 5) recent.pop_back();
    }

    inline float saved(char const* key, double fallback) {
        return static_cast<float>(Mod::get()->getSavedValue<double>(key, fallback));
    }

    inline auto path() {
        return Mod::get()->getSaveDir() / "last_run.cryo";
    }

    inline void save() {
        if (inputs.empty()) {
            notify("Nothing recorded");
            return;
        }
        std::ostringstream out;
        for (auto const& i : inputs) {
            out << i.tick << ' ' << i.button << ' ' << i.player1 << ' ' << i.down << '\n';
        }
        if (utils::file::writeString(path(), out.str())) {
            notify(fmt::format("Saved {} inputs", inputs.size()));
        }
        else {
            notify("Save failed");
        }
    }

    inline void load() {
        auto data = utils::file::readString(path());
        if (!data) return;
        std::istringstream in(data.unwrap());
        Input i {};
        inputs.clear();
        while (in >> i.tick >> i.button >> i.player1 >> i.down) inputs.push_back(i);
    }
}
