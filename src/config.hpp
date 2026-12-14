#ifndef ANT_PROJECT_CONFIG_HPP
#define ANT_PROJECT_CONFIG_HPP

#include <array>
#include <cstdint>
#include <optional>

struct SimulationConfig {
    int gridWidth = 211;
    int gridHeight = 201;
    std::optional<std::uint32_t> seed;
    double obstacleCoverage = 0.30;
    // Fractions du nombre de blocs, pour des tailles de 1 à 6 cases.
    std::array<double, 6> obstacleBlockFractions{0.50, 0.30, 0.10, 0.05, 0.04, 0.01};
    double smallFoodCoverage = 0.0002;
    double smallFoodUnits = 10.0;
    int largeFoodStockCount = 2;
    int largeFoodStockCells = 5;
    double largeFoodStockUnits = 100000.0;
    int foodBorderDistance = 2;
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

#endif
