#include "cell.hpp"
#include <algorithm>

Cell::Cell()
    : type(CellType::EMPTY), foodAmount(0.0), pheromoneLevel(0.0), explored(false)
{
}

Cell::Cell(CellType type)
    : type(type), foodAmount(0.0), pheromoneLevel(0.0), explored(false)
{
}

void Cell::evaporate(double rate)
{
    pheromoneLevel *= 1.0 - std::clamp(rate, 0.0, 1.0);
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

void Cell::setPheromoneLevel(double pheromone, double saturation)
{
    pheromoneLevel = std::clamp(pheromone, 0.0, std::max(0.0, saturation));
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