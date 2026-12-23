#include "colony.hpp"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>

#include "../config.hpp"
#include "ants/ant.hpp"
#include "ants/queen.hpp"
#include "ants/scout.hpp"
#include "ants/slaver.hpp"
#include "ants/soldier.hpp"
#include "ants/worker.hpp"
#include "cell.hpp"
#include "grid.hpp"

Colony::Colony(const Position& centerPos, double initialFood, const SimulationConfig& config)
    : config_(config),
      center_(centerPos),
      foodStock_(initialFood),
      pendingLarvaeBonus_(0),
      nextAntId_(1) {
    colonyCells_.push_back(center_);
}

Colony::~Colony() = default;

void Colony::initialize(Grid& grid, const SimulationConfig& config) {
    config_ = config;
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

const SimulationConfig& Colony::getConfig() const {
    return config_;
}

double Colony::getFoodStock() const {
    return foodStock_;
}

void Colony::depositFood(double amount) {
    if (amount > 0.0) {
        foodStock_ += amount;
    }
}

int Colony::getPendingLarvaeBonus() const {
    return pendingLarvaeBonus_;
}

bool Colony::consumeFood(double amount) {
    if (amount <= 0.0) {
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
                id, pos, center_, maxAgeHours, config.majorWorkerPheromoneReserve,
                config.workerMinorDays * config.hoursPerDay));
            break;
        }
        case AntRole::SCOUT: {
            members_.push_back(std::make_unique<Scout>(
                id, pos, center_, maxAgeHours, config.scoutMinorDays * config.hoursPerDay));
            break;
        }
        case AntRole::SOLDIER: {
            members_.push_back(std::make_unique<Soldier>(
                id, pos, center_, maxAgeHours, config.soldierPatrolDays * config.hoursPerDay));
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

void Colony::notifyQueenAttacked() {
    if (isQueenAlive()) {
        queen_->notifyAttacked();
    }
}

void Colony::resolveFights(const SimulationConfig& config) {
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    for (const auto& ant : members_) {
        auto* soldier = dynamic_cast<Soldier*>(ant.get());
        if (soldier == nullptr || !soldier->isAlive()) {
            continue;
        }
        // Un soldat ne peut tenter de tuer qu'un seul esclavagiste par tour.
        const auto target = std::find_if(intruders_.begin(), intruders_.end(),
            [soldier](const std::unique_ptr<Slaver>& slaver) {
                return slaver->isAlive() && slaver->getPosition() == soldier->getPosition();
            });
        if (target != intruders_.end() && chance(Ant::randomGenerator()) < config.soldierKillProbability) {
            soldier->fightSlaver(**target, *this);
        }
    }
}

void Colony::rescueLarvae(int count) {
    if (count > 0) {
        pendingLarvaeBonus_ += count;
    }
}

void Colony::updateExpansion(Grid& grid, int expansionThreshold) {
    if (expansionThreshold <= 0) {
        throw std::invalid_argument("Colony expansion threshold must be positive");
    }
    if (!grid.isValidPosition(center_) || grid.getCell(center_).getType() != CellType::COLONY) {
        throw std::invalid_argument("Colony center must belong to an existing nest");
    }

    const size_t population = getTotalPopulation();
    const size_t required = std::max(size_t{1}, population / expansionThreshold +
                                              (population % expansionThreshold != 0));
    if (required <= colonyCells_.size()) {
        return;
    }

    const auto width = static_cast<size_t>(grid.getWidth());
    std::vector<unsigned char> visited(width * grid.getHeight(), 0);
    const auto indexOf = [width](const Position& pos) {
        return static_cast<size_t>(pos.getY()) * width + pos.getX();
    };
    std::vector<Position> frontier{center_};
    visited[indexOf(center_)] = 1;

    // Collect the whole existing nest before selecting any new cells.
    for (size_t i = 0; i < frontier.size(); ++i) {
        for (const Position& neighbor : grid.getNeighbors(frontier[i])) {
            if (!visited[indexOf(neighbor)] && grid.getCell(neighbor).getType() == CellType::COLONY) {
                visited[indexOf(neighbor)] = 1;
                frontier.push_back(neighbor);
            }
        }
    }

    const size_t existing = frontier.size();
    const size_t target = std::max(existing, required);
    for (size_t i = 0; i < frontier.size() && frontier.size() < target; ++i) {
        for (const Position& neighbor : grid.getNeighbors(frontier[i])) {
            if (visited[indexOf(neighbor)]) {
                continue;
            }
            visited[indexOf(neighbor)] = 1;
            if (grid.getCell(neighbor).getType() != CellType::EMPTY) {
                continue;
            }
            frontier.push_back(neighbor);
            if (frontier.size() == target) {
                break;
            }
        }
    }

    if (frontier.size() < target) {
        throw std::runtime_error("Insufficient empty space to expand the colony");
    }

    for (size_t i = existing; i < frontier.size(); ++i) {
        Cell& cell = grid.getCell(frontier[i]);
        cell.setType(CellType::COLONY);
        cell.setExplored(true);
    }
    colonyCells_ = std::move(frontier);
}

void Colony::stepAll(Grid& grid, const SimulationConfig& config, int currentHour) {
    rebuildOccupancy(grid);

    if (queen_ != nullptr && queen_->isAlive()) {
        queen_->step(grid, *this);
    }

    // Les esclavagistes bougent d'abord : les soldats réagissent à leur position du tour.
    for (const auto& slaver : intruders_) {
        if (slaver != nullptr && slaver->isAlive()) {
            slaver->step(grid, *this);
        }
    }

    for (const auto& ant : members_) {
        if (ant != nullptr && ant->isAlive()) {
            ant->step(grid, *this);
        }
    }

    resolveFights(config);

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
        std::mt19937& rng = Ant::randomGenerator();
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

void Colony::rebuildOccupancy(Grid& grid) const {
    grid.clearOccupancy();
    const auto occupy = [&grid](const Ant& ant) {
        if (ant.isAlive() && grid.isValidPosition(ant.getPosition())) {
            grid.addOccupant(ant.getPosition());
        }
    };
    if (queen_ != nullptr) {
        occupy(*queen_);
    }
    for (const auto& ant : members_) {
        occupy(*ant);
    }
    for (const auto& slaver : intruders_) {
        occupy(*slaver);
    }
}

bool Colony::isQueenAlive() const {
    return queen_ != nullptr && queen_->isAlive();
}

size_t Colony::getTotalPopulation() const {
    return (isQueenAlive() ? 1u : 0u) + std::count_if(members_.begin(), members_.end(),
        [](const std::unique_ptr<Ant>& ant) { return ant->isAlive(); });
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