#include "simulation.hpp"

#include <iostream>
#include <stdexcept>

Simulator::Simulator(const SimulationConfig& config, const std::string& logPath) : config_(config), grid_(config_.gridWidth, config_.gridHeight), logger_(logPath), currentHour_(0), rng_(std::random_device{}()) {
    nextSlaverHour_ = computeNextSlaverHour();
}

int Simulator::computeNextSlaverHour() const {

    std::uniform_int_distribution<int> daysDist(config_.slaverMinIntervalDays, config_.slaverMaxIntervalDays);

    return currentHour_ + daysDist(rng_) * config_.hoursPerDay;
}

void Simulator::stepHour() {
    ++currentHour_;

    // TODO : appeler colony.stepHour(grid_, config_, currentHour_)
    if (currentHour_ % config_.hoursPerDay == 0) {
        // TODO : events (naissances, consommation, reset compteurs)
    }

    if (currentHour_ >= nextSlaverHour_) {
        // TODO : esclavagiste dans un coin
        nextSlaverHour_ = computeNextSlaverHour();
    }

    grid_.updatePheromones();

    double totalPheromones = 0.0;
    for (int y = 0; y < grid_.getHeight(); ++y) {
        for (int x = 0; x < grid_.getWidth(); ++x) {
            totalPheromones += grid_.getCell(Position(x, y)).getPheromoneLevel();
        }
    }

    logger_.logStep(currentHour_, 0, 0.0, totalPheromones);
}

void Simulator::run(IViewer* viewer) {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;

    while (currentHour_ < maxHours) {
        if (viewer != nullptr && !viewer->isOpen()) {
            break;
        }

        stepHour();

        if (viewer != nullptr) {
            viewer->render(grid_, currentHour_);
        }
    }
}