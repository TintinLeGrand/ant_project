#include "models/ants/queen.hpp"

#include "models/colony.hpp"

namespace {
constexpr int kQueenMaxHungerHours = 10 * 24;
}

Queen::Queen(int id, const Position& center, int maxAgeHours)
    : Ant(id, AntRole::QUEEN, center, center, maxAgeHours) {}

void Queen::step(Grid&, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    if (!isAlive()) {
        return;
    }

    if (colony.consumeFood(1)) {
        hungerHours = 0;
    } else {
        ++hungerHours;
        if (hungerHours >= kQueenMaxHungerHours) {
            alive = false;
        }
    }

    recordStep(pos);
}

void Queen::notifyAttacked() {
    attackedToday = true;
}

void Queen::resetDailyCounters() {
    attackedToday = false;
    birthsToday = 0;
}

bool Queen::isAttackedToday() const {
    return attackedToday;
}