#include "models/ants/scout.hpp"

#include <algorithm>
#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/grid.hpp"

Scout::Scout(int id,
             const Position& startPos,
             const Position& center,
             int maxAgeHours,
             int minorAgeHours)
    : Worker(id, AntRole::SCOUT, startPos, center, maxAgeHours, 0.0, minorAgeHours) {}

void Scout::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        return;
    }

    if (isMinor()) {
        wanderInNest(grid);
        return;
    }
    explore(grid);
}

void Scout::explore(Grid& grid) {
    const std::vector<Position> candidates = walkableNeighbors(grid, false);
    if (candidates.empty()) {
        return;
    }

    std::vector<Position> unexplored;
    for (const Position& candidate : candidates) {
        if (!grid.getCell(candidate).isExplored()) {
            unexplored.push_back(candidate);
        }
    }

    // En zone connue, garder son cap permet d'atteindre la frontière plus vite qu'une marche au hasard.
    Position next{pos.getX() + heading.getX(), pos.getY() + heading.getY()};
    if (!unexplored.empty()) {
        next = pickRandom(unexplored);
    } else if (heading == Position{0, 0} ||
               std::find(candidates.begin(), candidates.end(), next) == candidates.end()) {
        next = pickRandom(candidates);
    }

    const Position previous = pos;
    if (moveTo(grid, next)) {
        heading = Position{pos.getX() - previous.getX(), pos.getY() - previous.getY()};
        grid.getCell(pos).setExplore();
    }
}
