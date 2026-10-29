#pragma once

#include <cstddef>
#include <random>

namespace autopart::demo {
// Seeds must repeat exactly: keep the order of draws, and avoid std distributions, which vary by compiler.
class Dice {
public:
    int below(int count) {
        return count <= 1 ? 0 : static_cast<int>(engine_() % static_cast<unsigned>(count));
    }

    int between(int low, int high) { return high <= low ? low : low + below(high - low + 1); }

    bool chance(int percent) { return below(100) < percent; }

    template <class Choice, std::size_t count> const Choice& pick(const Choice (&choices)[count]) {
        return choices[below(static_cast<int>(count))];
    }

private:
    std::mt19937 engine_{20260515u};
};
}
