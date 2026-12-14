#include "simulation.hpp"

#include <array>
#include <limits>
#include <stdexcept>

#include "map_generator.hpp"

namespace {
SimulationConfig validatedConfig(const SimulationConfig& config) {
    if (config.hoursPerDay <= 0 || config.daysPerYear <= 0 || config.queenLifespanYears <= 0 ||
        config.slaverMinIntervalDays <= 0 || config.slaverMaxIntervalDays < config.slaverMinIntervalDays ||
        config.colonyExpansionThreshold <= 0) {
        throw std::invalid_argument("Parametres de temps ou de population invalides");
    }
    const auto hoursPerYear = static_cast<long long>(config.daysPerYear) * config.hoursPerDay;
    if (hoursPerYear > std::numeric_limits<int>::max() / config.queenLifespanYears ||
        static_cast<long long>(config.slaverMaxIntervalDays) * config.hoursPerDay >
            std::numeric_limits<int>::max() - hoursPerYear * config.queenLifespanYears) {
        throw std::invalid_argument("Duree de simulation trop grande");
    }
    return config;
}
}

Simulator::Simulator(const SimulationConfig& config, const std::string& logPath)
    : config_(validatedConfig(config)),
      rng_(config_.seed ? *config_.seed : std::random_device{}()),
      grid_(generateMap(config_, rng_)),
      colony_(Position(config_.gridWidth / 2, config_.gridHeight / 2), config_.initialColonyFood),
      logger_(logPath) {
    colony_.initialize(grid_, config_);
    nextSlaverHour_ = computeNextSlaverHour();
    logger_.writeHeader();
    logger_.logStep(0, static_cast<int>(colony_.getTotalPopulation()), colony_.getFoodStock(), 0.0,
                    config_.hoursPerDay);
}

int Simulator::computeNextSlaverHour() const {
    std::uniform_int_distribution<int> daysDist(config_.slaverMinIntervalDays, config_.slaverMaxIntervalDays);
    return currentHour_ + daysDist(rng_) * config_.hoursPerDay;
}

void Simulator::stepHour() {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;
    if (currentHour_ >= maxHours) {
        return;
    }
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
    logger_.logStep(currentHour_, static_cast<int>(colony_.getTotalPopulation()),
                    colony_.getFoodStock(), totalPheromones, config_.hoursPerDay);
}

void Simulator::run(IViewer* viewer) {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;
    while (currentHour_ < maxHours && colony_.isQueenAlive() &&
           (viewer == nullptr || viewer->isOpen())) {
        stepHour();
        if (viewer != nullptr) {
            viewer->render(grid_, currentHour_);
        }
    }
}
