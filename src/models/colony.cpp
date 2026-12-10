#include "colony.hpp"
#include "ants/ant.hpp"

Colony::Colony(const Position& center, double foodStock, int size)
    : center(center), foodStock(foodStock), size(size)
{
}

Colony::~Colony() = default;

Position Colony::getCenter() const
{
    return center;
}

void Colony::setCenter(const Position& center)
{
    this->center = center;
}

double Colony::getFoodStock() const
{
    return foodStock;
}

void Colony::setFoodStock(double foodStock)
{
    this->foodStock = foodStock;
}

int Colony::getSize() const
{
    return size;
}

void Colony::setSize(int size)
{
    this->size = size;
}

void Colony::addFood(double amount)
{
    foodStock += amount;
}

void Colony::consumeFood(double amount)
{
    foodStock -= amount;
}

const std::vector<std::unique_ptr<Ant>>& Colony::getAnts() const
{
    return ants;
}

void Colony::evolve(Grid& grid)
{
}

void Colony::spawnAnt()
{
}

void Colony::expand()
{
    size++;
}
