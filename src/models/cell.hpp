enum CellType
{
    // types
}

class Cell
{
private:
    CellType type;
    double foodAmount;
    double pheromoneLevel;
    bool explored;

public:
    Cell()
    {
    }

    void evaporate()
    {
        return;
    }

    void diffuse()
    {
        return;
    }
};