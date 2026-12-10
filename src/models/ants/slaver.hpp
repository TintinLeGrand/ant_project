#ifndef ANT_PROJECT_MODELS_SLAVER_HPP
#define ANT_PROJECT_MODELS_SLAVER_HPP

#include "models/ants/ant.hpp"
#include "models/position.hpp"

class Slaver : public Ant {
public:
    Slaver(int id,
           const Position& startPos,
           const Position& colonyCenter,
           int maxAgeHours);

    void step(Grid& grid, Colony& colony) override;

    int getStolenLarvae() const;
    bool isReturning() const;
    void captureLarvae(int count);

private:
    int stolenLarvae = 0;
    bool returningToEnemyNest = false;
    Position entryCorner;
    int hoursWithoutFood = 0;
};

#endif