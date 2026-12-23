#include "models/ants/worker.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

namespace {
constexpr int kMinorDaysThreshold = 15;
constexpr int kHoursPerDay = 24;
constexpr double kFoodUnit = 1.0;
constexpr double kPheromoneSaturation = 1000.0;
constexpr double kBaseReturnPheromone = 40.0;
constexpr double kMinPheromoneDeposit = 1.0;

std::mt19937& workerRng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}

int stepToward(int current, int target) {
    if (current < target) {
        return current + 1;
    }
    if (current > target) {
        return current - 1;
    }
    return current;
}

int manhattanDistance(const Position& a, const Position& b) {
    return std::abs(a.getX() - b.getX()) + std::abs(a.getY() - b.getY());
}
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
      initialReserve(reserve > 0.0 ? reserve : 500.0),
      lastDirection{0, 0},
      returnSteps(0) {}

void Worker::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        dropFoodIfCarrying(grid);
        return;
    }

    if (isMinor()) {
        setPosition(colonyCenter);
        recordStep(pos);
        return;
    }

    if (carryingFood || returningHome) {
        stepReturning(grid, colony);
    } else {
        stepSearching(grid);
    }

    recordStep(pos);
}

void Worker::stepSearching(Grid& grid) {
    if (grid.isValidPosition(pos)) {
        Cell& currentCell = grid.getCell(pos);
        if (currentCell.getFoodAmount() > 0.0) {
            const double taken = std::min(kFoodUnit, currentCell.getFoodAmount());
            currentCell.removeFoodAmount(taken);
            carryingFood = true;
            returningHome = true;
            returnSteps = 0;
            return;
        }
    }

    std::vector<Position> candidates;
    double bestPheromone = 0.0;
    std::vector<Position> bestPheromoneCells;

    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) {
                continue;
            }
            const Position next{pos.getX() + dx, pos.getY() + dy};
            if (!grid.isValidPosition(next)) {
                continue;
            }
            const Cell& cell = grid.getCell(next);
            if (cell.isObstacle() || !cell.isExplored()) {
                continue;
            }
            candidates.push_back(next);

            const double phero = cell.getPheromoneLevel();
            if (phero > bestPheromone) {
                bestPheromone = phero;
                bestPheromoneCells.clear();
                bestPheromoneCells.push_back(next);
            } else if (phero > 0.0 && phero == bestPheromone) {
                bestPheromoneCells.push_back(next);
            }
        }
    }

    if (candidates.empty()) {
        return;
    }

    Position chosen = candidates.front();
    if (!bestPheromoneCells.empty()) {
        std::uniform_int_distribution<std::size_t> dist(0, bestPheromoneCells.size() - 1);
        chosen = bestPheromoneCells[dist(workerRng())];
    } else if (lastDirection.getX() != 0 || lastDirection.getY() != 0) {
        const Position continuing{pos.getX() + lastDirection.getX(),
                                  pos.getY() + lastDirection.getY()};
        auto it = std::find(candidates.begin(), candidates.end(), continuing);
        if (it != candidates.end() &&
            manhattanDistance(*it, colonyCenter) >= manhattanDistance(pos, colonyCenter)) {
            chosen = *it;
        } else {
            std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
            chosen = candidates[dist(workerRng())];
        }
    } else {
        std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
        chosen = candidates[dist(workerRng())];
    }

    lastDirection = Position{chosen.getX() - pos.getX(), chosen.getY() - pos.getY()};
    setPosition(chosen);

    if (grid.isValidPosition(pos)) {
        Cell& landed = grid.getCell(pos);
        if (landed.getFoodAmount() > 0.0) {
            const double taken = std::min(kFoodUnit, landed.getFoodAmount());
            landed.removeFoodAmount(taken);
            carryingFood = true;
            returningHome = true;
            returnSteps = 0;
        }
    }
}

void Worker::stepReturning(Grid& grid, Colony& colony) {
    if (pos == colonyCenter) {
        colony.depositFood(1);
        carryingFood = false;
        returningHome = false;
        pheromoneReserve = initialReserve;
        returnSteps = 0;
        return;
    }

    const Position direct{
        stepToward(pos.getX(), colonyCenter.getX()),
        stepToward(pos.getY(), colonyCenter.getY())
    };

    Position next = direct;
    if (!grid.isValidPosition(next) || grid.getCell(next).isObstacle()) {
        int bestDist = manhattanDistance(pos, colonyCenter);
        std::vector<Position> fallback;

        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) {
                    continue;
                }
                const Position cand{pos.getX() + dx, pos.getY() + dy};
                if (!grid.isValidPosition(cand) || grid.getCell(cand).isObstacle()) {
                    continue;
                }
                const int d = manhattanDistance(cand, colonyCenter);
                if (d < bestDist) {
                    bestDist = d;
                    fallback.clear();
                    fallback.push_back(cand);
                } else if (d == bestDist) {
                    fallback.push_back(cand);
                }
            }
        }

        if (!fallback.empty()) {
            std::uniform_int_distribution<std::size_t> dist(0, fallback.size() - 1);
            next = fallback[dist(workerRng())];
        } else {
            next = pos;
        }
    }

    if (!(next == pos) && grid.isValidPosition(next) && !grid.getCell(next).isObstacle()) {
        setPosition(next);
        ++returnSteps;
        depositTrailPheromone(grid.getCell(pos), returnSteps);
    }

    if (pos == colonyCenter) {
        colony.depositFood(1);
        carryingFood = false;
        returningHome = false;
        pheromoneReserve = initialReserve;
        returnSteps = 0;
    }
}

void Worker::depositTrailPheromone(Cell& cell, int stepIndex) {
    if (pheromoneReserve <= 0.0) {
        return;
    }

    const double decayed = kBaseReturnPheromone / static_cast<double>(std::max(1, stepIndex));
    const double desired = std::max(kMinPheromoneDeposit, decayed);
    const double amount = std::min({
        desired,
        pheromoneReserve,
        std::max(0.0, kPheromoneSaturation - cell.getPheromoneLevel())
    });

    if (amount > 0.0) {
        cell.setPheromoneLevel(cell.getPheromoneLevel() + amount);
        pheromoneReserve -= amount;
    }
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
        grid.getCell(pos).addFoodAmount(kFoodUnit);
    }
    carryingFood = false;
    returningHome = false;
}