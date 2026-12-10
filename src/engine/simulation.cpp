#include "simulation.hpp"

#include <array>
#include <random>
#include <stdexcept>

#include "../models/cell.hpp"
#include "../models/grid.hpp"
#include "../models/position.hpp"

Simulator::Simulator(const SimulationConfig& config, const std::string& logPath)
    : config_(config),
      grid_(config_.gridWidth, config_.gridHeight),
      colony_(Position(config_.gridWidth / 2, config_.gridHeight / 2), config_.initialColonyFood),
      logger_(logPath),
      currentHour_(0),
      rng_(std::random_device{}()) {
    colony_.initialize(grid_, config_);
    nextSlaverHour_ = computeNextSlaverHour();
}

int Simulator::computeNextSlaverHour() const {
    std::uniform_int_distribution<int> daysDist(config_.slaverMinIntervalDays, config_.slaverMaxIntervalDays);
    return currentHour_ + daysDist(rng_) * config_.hoursPerDay;
}

void Simulator::stepHour() {
    ++currentHour_;

    colony_.stepAll(grid_, config_, currentHour_);

    if (currentHour_ >= nextSlaverHour_) {
        const std::array<Position, 4> corners{
            Position(0, 0),
            Position(grid_.getWidth() - 1, 0),
            Position(0, grid_.getHeight() - 1),
            Position(grid_.getWidth() - 1, grid_.getHeight() - 1)
        };
        std::uniform_int_distribution<std::size_t> cornerDist(0, corners.size() - 1);
        const int antMaxAgeHours = config_.antLifespanYears * config_.daysPerYear * config_.hoursPerDay;
        colony_.spawnSlaver(corners[cornerDist(rng_)], antMaxAgeHours);
        nextSlaverHour_ = computeNextSlaverHour();
    }

    grid_.updatePheromones();

    double totalPheromones = 0.0;
    for (int y = 0; y < grid_.getHeight(); ++y) {
        for (int x = 0; x < grid_.getWidth(); ++x) {
            totalPheromones += grid_.getCell(Position(x, y)).getPheromoneLevel();
        }
    }

    logger_.logStep(currentHour_,
                    static_cast<int>(colony_.getTotalPopulation()),
                    static_cast<double>(colony_.getFoodStock()),
                    totalPheromones);
}

void Simulator::run(IViewer* viewer) {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;

    while (currentHour_ < maxHours && colony_.isQueenAlive()) {
        if (viewer != nullptr && !viewer->isOpen()) {
            break;
        }

        stepHour();

        if (viewer != nullptr) {
            viewer->render(grid_, currentHour_);
        }
    }
}
