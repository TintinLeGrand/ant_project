#include "engine/simulation.hpp"

Simulator::Simulator(const SimulationConfig& config, EvolutionLogger& logger, unsigned int seed)
    : config_(config),
      logger_(logger),
      currentHour_(0),
      nextSlaverHour_(0),
      rng_(seed) {
    logger_.writeHeader();
    nextSlaverHour_ = computeNextSlaverHour();
}

int Simulator::computeNextSlaverHour() {
    std::uniform_int_distribution<int> daysDist(
        config_.slaverMinIntervalDays, config_.slaverMaxIntervalDays);
    return currentHour_ + daysDist(rng_) * config_.hoursPerDay;
}

bool Simulator::stepHour() {
    ++currentHour_;
    bool slaverSpawned = false;

    if (currentHour_ >= nextSlaverHour_) {
        slaverSpawned = true;
        nextSlaverHour_ = computeNextSlaverHour();
    }

    // TODO : brancher Grid et Colony
    logger_.logStep(currentHour_, 0, static_cast<double>(config_.initialColonyFood), 0.0);

    return slaverSpawned;
}

void Simulator::run(IViewer* viewer) {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;

    while (currentHour_ < maxHours) {
        if (viewer != nullptr && !viewer->isOpen()) {
            break;
        }

        stepHour();

        if (viewer != nullptr) {
            viewer->render(currentHour_, 0);
        }
    }
}