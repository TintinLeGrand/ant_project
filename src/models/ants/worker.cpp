#include "models/ants/worker.hpp"

#include "models/cell.hpp"
#include "models/grid.hpp"

namespace {
constexpr int kMinorDaysThreshold = 15;
constexpr int kHoursPerDay = 24;
}

Worker::Worker(int id,
               const Position& startPos,
               const Position& center,
               int maxAgeHours,
               double reserve)
    : Worker(id, AntRole::WORKER, startPos, center, maxAgeHours, reserve) {}

Worker::Worker(int id,
               AntRole role,
               const Position& startPos,
               const Position& center,
               int maxAgeHours,
               double reserve)
    : Ant(id, role, startPos, center, maxAgeHours),
      carryingFood(false),
      returningHome(false),
      pheromoneReserve(reserve),
      lastDirection{0, 0} {}

void Worker::step(Grid& grid, Colony&) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    if (!isAlive()) {
        dropFoodIfCarrying(grid);
        return;
    }

    recordStep(pos);
}

WorkerStage Worker::getStage() const {
    if (ageHours < kMinorDaysThreshold * kHoursPerDay) {
        return WorkerStage::MINOR;
    }
    return WorkerStage::MAJOR;
}

bool Worker::isMinor() const {
    return getStage() == WorkerStage::MINOR;
}

bool Worker::isCarryingFood() const {
    return carryingFood;
}

void Worker::dropFoodIfCarrying(Grid& grid) {
    if (!carryingFood) {
        return;
    }
    if (grid.isValidPosition(pos)) {
        grid.getCell(pos).addFoodAmount(1.0);
    }
    carryingFood = false;
}