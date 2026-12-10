#ifndef TESTS_FIXTURES_EXAMPLE_GRID_HPP
#define TESTS_FIXTURES_EXAMPLE_GRID_HPP

#include "models/grid.hpp"
#include "models/cell.hpp"
#include "models/position.hpp"

inline Grid makeExampleGrid()
{
    static const CellType layout[7][7] = {
        {CellType::EMPTY, CellType::EMPTY, CellType::EMPTY, CellType::OBSTACLE, CellType::EMPTY, CellType::EMPTY, CellType::FOOD},
        {CellType::OBSTACLE, CellType::OBSTACLE, CellType::EMPTY, CellType::EMPTY, CellType::FOOD, CellType::EMPTY, CellType::EMPTY},
        {CellType::OBSTACLE, CellType::OBSTACLE, CellType::EMPTY, CellType::OBSTACLE, CellType::OBSTACLE, CellType::OBSTACLE, CellType::EMPTY},
        {CellType::EMPTY, CellType::EMPTY, CellType::EMPTY, CellType::COLONY, CellType::EMPTY, CellType::EMPTY, CellType::EMPTY},
        {CellType::EMPTY, CellType::OBSTACLE, CellType::EMPTY, CellType::OBSTACLE, CellType::EMPTY, CellType::EMPTY, CellType::OBSTACLE},
        {CellType::FOOD, CellType::EMPTY, CellType::EMPTY, CellType::EMPTY, CellType::EMPTY, CellType::EMPTY, CellType::EMPTY},
        {CellType::FOOD, CellType::FOOD, CellType::OBSTACLE, CellType::EMPTY, CellType::FOOD, CellType::EMPTY, CellType::OBSTACLE},
    };

    Grid grid(7, 7);

    for (int y = 0; y < 7; ++y)
        for (int x = 0; x < 7; ++x)
            grid.setCell(Position(x, y), Cell(layout[y][x]));

    return grid;
}

#endif
