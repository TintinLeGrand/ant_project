#include "cell.hpp"

Cell::Cell()
    : type(CellType::EMPTY), foodAmount(0.0), pheromoneLevel(0.0), explored(false)
{
}

Cell::Cell(CellType type)
    : type(type), foodAmount(0.0), pheromoneLevel(0.0), explored(false)
{
}

void Cell::evaporate()
{
    return;
}

void Cell::diffuse()
{
    return;
}

CellType Cell::getType() const
{
    return type;
}

double Cell::getFoodAmount() const
{
    return foodAmount;
}

double Cell::getPheromoneLevel() const
{
    return pheromoneLevel;
}

bool Cell::isExplored() const
{
    return explored;
}
