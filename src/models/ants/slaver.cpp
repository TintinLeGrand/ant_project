#include "models/ants/slaver.hpp"

#include <algorithm>
#include <cstdlib>

#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/grid.hpp"

namespace {
constexpr int kMaxHungerHours = 10 * 24;
constexpr int kMaxStolenLarvae = 2;

int stepToward(int current, int target) {
    if (current < target) {
        return current + 1;
    }
    if (current > target) {
        return current - 1;
    }
    return current;
}
}

Slaver::Slaver(int id,
               const Position& startPos,
               const Position& colonyCenter,
               int maxAgeHours)
    : Ant(id, AntRole::SLAVER, startPos, colonyCenter, maxAgeHours),
      stolenLarvae(0),
      returningToEnemyNest(false),
      entryCorner(startPos),
      hoursWithoutFood(0) {}

void Slaver::step(Grid& grid, Colony&) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    if (!isAlive()) {
        return;
    }

    ++hoursWithoutFood;
    if (hoursWithoutFood >= kMaxHungerHours) {
        alive = false;
        return;
    }

    const Position target = returningToEnemyNest ? entryCorner : colonyCenter;
    const Position next{
        stepToward(pos.getX(), target.getX()),
        stepToward(pos.getY(), target.getY())
    };

    if (grid.isValidPosition(next) && !grid.getCell(next).isObstacle()) {
        setPosition(next);
    }

    if (!returningToEnemyNest && pos == colonyCenter) {
        captureLarvae(kMaxStolenLarvae);
    } else if (returningToEnemyNest && stolenLarvae > 0 && pos == entryCorner) {
        alive = false;
    }

    recordStep(pos);
}

int Slaver::getStolenLarvae() const {
    return stolenLarvae;
}

bool Slaver::isReturning() const {
    return returningToEnemyNest;
}

void Slaver::captureLarvae(int count) {
    if (count <= 0) {
        return;
    }
    stolenLarvae = std::min(kMaxStolenLarvae, stolenLarvae + count);
    returningToEnemyNest = true;
}