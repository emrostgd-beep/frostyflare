#pragma once
#include <Geode/Geode.hpp>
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

    inline float saved(char const* key, double fallback) {
        return static_cast<float>(Mod::get()->getSavedValue<double>(key, fallback));
    }

    inline auto path() {
        return Mod::get()->getSaveDir() / "last_run.cryo";
    }

    inline bool save() {
        if (inputs.empty()) return false;
        std::ostringstream out;
        for (auto const& i : inputs) {
            out << i.tick << ' ' << i.button << ' ' << i.player1 << ' ' << i.down << '\n';
        }
        return static_cast<bool>(utils::file::writeString(path(), out.str()));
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
