#include "models/ants/soldier.hpp"

#include <random>
#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/grid.hpp"

namespace {
std::mt19937& soldierRng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}
}

Soldier::Soldier(int id,
                 const Position& startPos,
                 const Position& center,
                 int maxAgeHours)
    : Ant(id, AntRole::SOLDIER, startPos, center, maxAgeHours) {}

void Soldier::step(Grid& grid, Colony&) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    if (!isAlive()) {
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

void Soldier::fightSlaver(Slaver&) {
    if (!isAlive()) {
        return;
    }
    // TODO : combat + recueration larves on a besoind de colony et slaver
}