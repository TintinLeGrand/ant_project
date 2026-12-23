#include "models/ants/soldier.hpp"

#include <random>
#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/ants/slaver.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

namespace {
constexpr int kReturnToCenterDays = 100;
constexpr int kHoursPerDay = 24;

std::mt19937& soldierRng() {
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
}

Soldier::Soldier(int id,
                 const Position& startPos,
                 const Position& center,
                 int maxAgeHours)
    : Ant(id, AntRole::SOLDIER, startPos, center, maxAgeHours) {}

void Soldier::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        return;
    }

    if (ageHours > 0 && ageHours % (kReturnToCenterDays * kHoursPerDay) == 0) {
        while (!(pos == colonyCenter)) {
            const Position next{
                stepToward(pos.getX(), colonyCenter.getX()),
                stepToward(pos.getY(), colonyCenter.getY())
            };
            if (!grid.isValidPosition(next) || grid.getCell(next).isObstacle()) {
                break;
            }
            setPosition(next);
        }
        recordStep(pos);
        return;
    }

    std::vector<Position> candidates;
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
            if (!cell.isExplored() || cell.getType() == CellType::OBSTACLE) {
                continue;
            }
            candidates.push_back(next);
        }
    }

    if (!candidates.empty()) {
        std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
        setPosition(candidates[dist(soldierRng())]);
    }

    recordStep(pos);
}

void Soldier::fightSlaver(Slaver& enemy) {
    if (!isAlive() || !enemy.isAlive()) {
        return;
    }
    enemy.alive = false;
}

void Soldier::fightSlaver(Slaver& enemy, Colony& colony) {
    if (!isAlive() || !enemy.isAlive()) {
        return;
    }
    const int rescued = enemy.getStolenLarvae();
    enemy.alive = false;
    if (rescued > 0) {
        colony.rescueLarvae(rescued);
    }
}