#ifndef ANT_PROJECT_MODELS_WORKER_HPP
#define ANT_PROJECT_MODELS_WORKER_HPP

#include "models/ants/ant.hpp"
#include "models/ants/ant_role.hpp"
#include "models/ants/worker_stage.hpp"
#include "models/position.hpp"

class Cell;

class Worker : public Ant {
public:
    Worker(int id,
           const Position& startPos,
           const Position& center,
           int maxAgeHours,
           double reserve);

    void step(Grid& grid, Colony& colony) override;
    WorkerStage getStage() const;
    bool isMinor() const;
    bool isCarryingFood() const;
    void dropFoodIfCarrying(Grid& grid);

protected:
    Worker(int id,
           AntRole role,
           const Position& startPos,
           const Position& center,
           int maxAgeHours,
           double reserve);

private:
    void stepSearching(Grid& grid);
    void stepReturning(Grid& grid, Colony& colony);
    void depositTrailPheromone(Cell& cell, int stepIndex);

    bool carryingFood = false;
    bool returningHome = false;
    double pheromoneReserve = 0.0;
    double initialReserve = 500.0;
    Position lastDirection{0, 0};
    int returnSteps = 0;
};

#endif