#ifndef MODELS_CELL_HPP
#define MODELS_CELL_HPP

enum class CellType
{
    EMPTY,
    FOOD,
    NEST,
    OBSTACLE
};

class Cell
{
private:
    CellType type;
    double foodAmount;
    double pheromoneLevel;
    bool explored;

public:
    Cell();
    explicit Cell(CellType type);

    void evaporate();
    void diffuse();

    CellType getType() const;
    double getFoodAmount() const;
    void addFoodAmount(double food);
    void removeFoodAmount(double food);
    double getPheromoneLevel() const;
    void setPheromoneLevel(double pheromone);
    bool isExplored() const;
    void setExplore();
};

#endif
