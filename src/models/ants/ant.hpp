#ifndef ANT_PROJECT_MODELS_ANT_HPP
#define ANT_PROJECT_MODELS_ANT_HPP

#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/position.hpp"

class Grid;
class Colony;

class Ant {
    friend class Soldier;
public:
    Ant(int id,
        AntRole role,
        const Position& startPos,
        const Position& center,
        int maxAge);
    virtual ~Ant() = default;

    int getId() const;
    AntRole getRole() const;
    const Position& getPosition() const;
    void setPosition(const Position& p);
    int getAgeHours() const;
    bool isAlive() const;

    virtual void step(Grid& grid, Colony& colony) = 0;
    virtual void advanceAge();

protected:
    void recordStep(const Position& p);

    int id;
    AntRole role;
    Position pos;
    Position colonyCenter;
    int ageHours;
    int maxAgeHours;
    bool alive;
    std::vector<Position> pathMemory;
};

#endif