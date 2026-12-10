#include "models/ants/scout.hpp"

#include <random>
#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/grid.hpp"

namespace {
constexpr int kScoutMinorDays = 2;
constexpr int kHoursPerDay = 24;

std::mt19937& scoutRng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}
}

Scout::Scout(int id,
             const Position& startPos,
             const Position& center,
             int maxAgeHours)
    : Worker(id, AntRole::SCOUT, startPos, center, maxAgeHours, 0.0) {}

void Scout::step(Grid& grid, Colony&) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    if (!isAlive()) {
        dropFoodIfCarrying(grid);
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
            if (grid.getCell(next).getType() == CellType::OBSTACLE) {
                continue;
            }
            candidates.push_back(next);
        }
    }

    if (!candidates.empty()) {
        std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
        setPosition(candidates[dist(scoutRng())]);
        if (grid.isValidPosition(pos)) {
            grid.getCell(pos).setExplore();
        }
    }

    recordStep(pos);
}

bool Scout::isMinor() const {
    return ageHours < kScoutMinorDays * kHoursPerDay;
}