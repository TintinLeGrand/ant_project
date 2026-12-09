#ifndef MODELS_COLONY_HPP
#define MODELS_COLONY_HPP

#include <vector>
#include <memory>
#include "position.hpp"

class Ant;
class Grid;

class Colony
{
private:
    Position center;
    double foodStock;
    int size;
    std::vector<std::unique_ptr<Ant>> ants;

public:
    Colony(const Position& center, double foodStock, int size);
    ~Colony();

    Position getCenter() const;
    void setCenter(const Position& center);
    double getFoodStock() const;
    void setFoodStock(double foodStock);
    int getSize() const;
    void setSize(int size);

    void addFood(double amount);
    void consumeFood(double amount);

    const std::vector<std::unique_ptr<Ant>>& getAnts() const;

    void evolve(Grid& grid);
    void spawnAnt();
    void expand();
};

#endif
