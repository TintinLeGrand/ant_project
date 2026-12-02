#ifndef ANT_PROJECT_ENGINE_SIMULATION_HPP
#define ANT_PROJECT_ENGINE_SIMULATION_HPP

#include <fstream>
#include <random>
#include <string>

#include "../models/grid.hpp"

class Colony;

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

class EvolutionLogger {
public:
    explicit EvolutionLogger(const std::string& filename);
    ~EvolutionLogger();

    EvolutionLogger(const EvolutionLogger&) = delete;
    EvolutionLogger& operator=(const EvolutionLogger&) = delete;

    void writeHeader();
    void logStep(int hour, const Grid& grid /*, const Colony& colony */);

private:
    std::ofstream outputFile_;
};

class IViewer {
public:
    virtual ~IViewer() = default;
    virtual void render(const Grid& grid, int currentHour) = 0;
    virtual bool isOpen() const = 0;
};

class Simulator {
public:
    Simulator(const SimulationConfig& config, const std::string& logPath = "evolution.txt");

    void run(IViewer* viewer = nullptr);
    void stepHour();

    int getCurrentHour() const { return currentHour_; }
    const SimulationConfig& getConfig() const { return config_; }
    Grid& getGrid() { return grid_; }
    const Grid& getGrid() const { return grid_; }

private:
    int computeNextSlaverHour() const;

    SimulationConfig config_;
    Grid grid_;
    EvolutionLogger logger_;
    int currentHour_ = 0;
    int nextSlaverHour_ = 0;
    mutable std::mt19937 rng_;
};

#endif