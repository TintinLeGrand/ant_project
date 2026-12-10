#ifndef ANT_PROJECT_MODELS_SCOUT_HPP
#define ANT_PROJECT_MODELS_SCOUT_HPP

#include "models/position.hpp"
#include "models/ants/worker.hpp"

class Scout : public Worker {
public:
    Scout(int id,
          const Position& startPos,
          const Position& center,
          int maxAgeHours);

    void step(Grid& grid, Colony& colony) override;
    bool isMinor() const;
};

#endif