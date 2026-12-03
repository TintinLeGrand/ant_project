#ifndef ANT_PROJECT_ENGINE_SIMULATION_HPP
#define ANT_PROJECT_ENGINE_SIMULATION_HPP

#include <random>

#include "engine/evolution_logger.hpp"
#include "ui/renderer.hpp"

struct SimulationConfig {
    int gridWidth = 211;
    int gridHeight = 201;
    int initialColonyFood = 2;
    int maxCellCapacity = 12;
    int maxColonyCellCapacity = 100;
    int colonyExpansionThreshold = 100;
    double pheromoneSaturation = 1000.0;
    double evaporationRate = 0.05;
    double diffusionRate = 0.002;
    double majorWorkerPheromoneReserve = 500.0;
    int slaverMinIntervalDays = 5;
    int slaverMaxIntervalDays = 10;
    int queenLifespanYears = 10;
    int antLifespanYears = 1;
    int hoursPerDay = 24;
    int daysPerYear = 365;
};

class Simulator {
public:
    Simulator(const SimulationConfig& config, EvolutionLogger& logger, unsigned int seed = std::random_device{}());

    void run(IViewer* viewer = nullptr);
    bool stepHour();

    int getCurrentHour() const { 
        return currentHour_; 
    }

    const SimulationConfig& getConfig() const { 
        return config_; 
    }

private:
    int computeNextSlaverHour();

    SimulationConfig config_;
    EvolutionLogger& logger_;
    int currentHour_;
    int nextSlaverHour_;
    std::mt19937 rng_;
};

#endif