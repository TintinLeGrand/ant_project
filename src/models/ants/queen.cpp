#include "models/ants/queen.hpp"

#include "config.hpp"
#include "models/colony.hpp"

Queen::Queen(int id, const Position& center, int maxAgeHours)
    : Ant(id, AntRole::QUEEN, center, center, maxAgeHours) {}

void Queen::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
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

double Queen::getDailyRation(const SimulationConfig& config) const {
    return config.queenDailyFood;
}
