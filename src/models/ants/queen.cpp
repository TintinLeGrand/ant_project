#include "models/ants/queen.hpp"

Queen::Queen(int id, const Position& center, int maxAgeHours)
    : Ant(id, AntRole::QUEEN, center, center, maxAgeHours) {}

void Queen::step(Grid&, Colony&) {
    if (!isAlive()) {
        return;
    }
    advanceAge();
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