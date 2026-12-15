#include "colony.hpp"

#include <algorithm>
#include <random>

#include "../engine/simulation.hpp"
#include "ants/ant.hpp"
#include "ants/queen.hpp"
#include "ants/scout.hpp"
#include "ants/slaver.hpp"
#include "ants/soldier.hpp"
#include "ants/worker.hpp"
#include "cell.hpp"
#include "grid.hpp"

Colony::Colony(const Position& centerPos, int initialFood)
    : center_(centerPos),
      foodStock_(initialFood),
      pendingLarvaeBonus_(0),
      nextAntId_(1) {
    colonyCells_.push_back(center_);
}

Colony::~Colony() = default;

void Colony::initialize(Grid& grid, const SimulationConfig& config) {
    colonyCells_.clear();
    colonyCells_.push_back(center_);
    members_.clear();
    intruders_.clear();
    pendingLarvaeBonus_ = 0;
    nextAntId_ = 1;

    if (grid.isValidPosition(center_)) {
        grid.getCell(center_).setType(CellType::COLONY);
        grid.getCell(center_).setExplored(true);
    }

    const int queenMaxAge = config.queenLifespanYears * config.daysPerYear * config.hoursPerDay;
    queen_ = std::make_unique<Queen>(nextAntId_++, center_, queenMaxAge);
}

const Position& Colony::getCenter() const {
    return center_;
}

int Colony::getFoodStock() const {
    return foodStock_;
}

void Colony::depositFood(int amount) {
    if (amount > 0) {
        foodStock_ += amount;
    }
}

int Colony::getPendingLarvaeBonus() const {
    return pendingLarvaeBonus_;
}

bool Colony::consumeFood(int amount) {
    if (amount <= 0) {
        return true;
    }
    if (foodStock_ < amount) {
        return false;
    }
    foodStock_ -= amount;
    return true;
}

void Colony::spawnAnt(AntRole role, const Position& pos, int maxAgeHours, const SimulationConfig& config) {
    const int id = nextAntId_++;

    switch (role) {
        case AntRole::QUEEN: {
            queen_ = std::make_unique<Queen>(id, pos, maxAgeHours);
            break;
        }
        case AntRole::WORKER: {
            members_.push_back(std::make_unique<Worker>(
                id, pos, center_, maxAgeHours, config.majorWorkerPheromoneReserve));
            break;
        }
        case AntRole::SCOUT: {
            members_.push_back(std::make_unique<Scout>(id, pos, center_, maxAgeHours));
            break;
        }
        case AntRole::SOLDIER: {
            members_.push_back(std::make_unique<Soldier>(id, pos, center_, maxAgeHours));
            break;
        }
        case AntRole::SLAVER: {
            spawnSlaver(pos, maxAgeHours);
            break;
        }
    }
}

void Colony::spawnSlaver(const Position& corner, int maxAgeHours) {
    intruders_.push_back(std::make_unique<Slaver>(nextAntId_++, corner, center_, maxAgeHours));
}

void Colony::rescueLarvae(int count) {
    if (count > 0) {
        pendingLarvaeBonus_ += count;
    }
}

void Colony::updateExpansion(Grid& grid, int expansionThreshold) {
    if (expansionThreshold <= 0) {
        return;
    }

    const size_t targetCells = 1 + (getTotalPopulation() / static_cast<size_t>(expansionThreshold));
    const Position dirs[4] = {
        Position(1, 0),
        Position(-1, 0),
        Position(0, 1),
        Position(0, -1)
    };

    while (colonyCells_.size() < targetCells) {
        bool expandedOne = false;

        for (const Position& cellPos : colonyCells_) {
            for (const Position& d : dirs) {
                const Position candidate(cellPos.getX() + d.getX(), cellPos.getY() + d.getY());
                if (!grid.isValidPosition(candidate)) {
                    continue;
                }
                Cell& cell = grid.getCell(candidate);
                if (cell.isObstacle() || cell.getType() == CellType::COLONY) {
                    continue;
                }
                cell.setType(CellType::COLONY);
                cell.setExplored(true);
                colonyCells_.push_back(candidate);
                expandedOne = true;
                break;
            }
            if (expandedOne) {
                break;
            }
        }

        if (!expandedOne) {
            break;
        }
    }
}

void Colony::stepAll(Grid& grid, const SimulationConfig& config, int currentHour) {
    if (queen_ != nullptr && queen_->isAlive()) {
        queen_->step(grid, *this);
    }

    for (const auto& ant : members_) {
        if (ant != nullptr && ant->isAlive()) {
            ant->step(grid, *this);
        }
    }

    for (const auto& slaver : intruders_) {
        if (slaver != nullptr && slaver->isAlive()) {
            slaver->step(grid, *this);
        }
    }

    members_.erase(
        std::remove_if(members_.begin(), members_.end(),
                       [](const std::unique_ptr<Ant>& ant) {
                           return ant == nullptr || !ant->isAlive();
                       }),
        members_.end());

    intruders_.erase(
        std::remove_if(intruders_.begin(), intruders_.end(),
                       [](const std::unique_ptr<Slaver>& slaver) {
                           return slaver == nullptr || !slaver->isAlive();
                       }),
        intruders_.end());

    if (currentHour % config.hoursPerDay == 0 && queen_ != nullptr && queen_->isAlive()) {
        static thread_local std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<double> dist(0.0, 1.0);

        const int antMaxAgeHours = config.antLifespanYears * config.daysPerYear * config.hoursPerDay;
        const int birthsCount = queen_->isAttackedToday() ? 0 : (2 + pendingLarvaeBonus_);
        pendingLarvaeBonus_ = 0;

        for (int i = 0; i < birthsCount; ++i) {
            AntRole role = AntRole::WORKER;
            if (nextAntId_ == 1) {
                role = AntRole::SCOUT;
            } else {
                const double r = dist(rng);
                if (r < 0.80) {
                    role = AntRole::WORKER;
                } else if (r < 0.95) {
                    role = AntRole::SOLDIER;
                } else {
                    role = AntRole::SCOUT;
                }
            }
            spawnAnt(role, center_, antMaxAgeHours, config);
        }

        queen_->resetDailyCounters();
    }

    updateExpansion(grid, config.colonyExpansionThreshold);
}

bool Colony::isQueenAlive() const {
    return queen_ != nullptr && queen_->isAlive();
}

size_t Colony::getTotalPopulation() const {
    return (isQueenAlive() ? 1u : 0u) + members_.size();
}

size_t Colony::getCountByRole(AntRole role) const {
    if (role == AntRole::QUEEN) {
        return isQueenAlive() ? 1u : 0u;
    }
    if (role == AntRole::SLAVER) {
        size_t aliveSlavers = 0;
        for (const auto& slaver : intruders_) {
            if (slaver != nullptr && slaver->isAlive()) {
                ++aliveSlavers;
            }
        }
        return aliveSlavers;
    }

    size_t count = 0;
    for (const auto& ant : members_) {
        if (ant != nullptr && ant->isAlive() && ant->getRole() == role) {
            ++count;
        }
    }
    return count;
}

const std::vector<Position>& Colony::getColonyCells() const {
    return colonyCells_;
}

const std::vector<std::unique_ptr<Ant>>& Colony::getMembers() const {
    return members_;
}

const std::vector<std::unique_ptr<Slaver>>& Colony::getIntruders() const {
    return intruders_;
}