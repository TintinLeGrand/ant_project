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

void Cell::setType(CellType newType)
{
    type = newType;
}

double Cell::getFoodAmount() const
{
    return foodAmount;
}

void Cell::addFoodAmount(double food)
{
    foodAmount += food;
}

void Cell::removeFoodAmount(double food)
{
    foodAmount -= food;
}

double Cell::getPheromoneLevel() const
{
    return pheromoneLevel;
}

void Cell::setPheromoneLevel(double pheromone)
{
    pheromoneLevel = pheromone;
}

bool Cell::isExplored() const
{
    return explored;
}

void Cell::setExplore()
{
    explored = true;
}

void Cell::setExplored(bool value)
{
    explored = value;
}

bool Cell::isObstacle() const
{
    return type == CellType::OBSTACLE;
}