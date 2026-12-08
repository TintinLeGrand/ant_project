#ifndef MODELS_GRID_HPP
#define MODELS_GRID_HPP

#include <vector>
#include "cell.hpp"
#include "position.hpp"

class Grid
{
private:
    int width;
    int height;
    std::vector<std::vector<Cell>> cells;

public:
    Grid(int width, int height);

    int getWidth() const;
    int getHeight() const;
    void setWidth(int width);
    void setHeight(int height);

    Cell& getCell(const Position& pos);
    const Cell& getCell(const Position& pos) const;
    void setCell(const Position& pos, const Cell& cell);

    void updatePheromones();
    bool isValidPosition(const Position& pos) const;
};

#endif
