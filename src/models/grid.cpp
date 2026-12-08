#include "grid.hpp"
#include <stdexcept>

Grid::Grid(int width, int height)
    : width(width), height(height), cells(height, std::vector<Cell>(width))
{
}

int Grid::getWidth() const
{
    return width;
}

int Grid::getHeight() const
{
    return height;
}

void Grid::setWidth(int newWidth)
{
    width = newWidth;
    for (auto& row : cells)
        row.resize(newWidth);
}

void Grid::setHeight(int newHeight)
{
    height = newHeight;
    cells.resize(newHeight, std::vector<Cell>(width));
}

Cell& Grid::getCell(const Position& pos)
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    return cells[pos.getY()][pos.getX()];
}

const Cell& Grid::getCell(const Position& pos) const
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    return cells[pos.getY()][pos.getX()];
}

void Grid::setCell(const Position& pos, const Cell& cell)
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    cells[pos.getY()][pos.getX()] = cell;
}

void Grid::updatePheromones()
{
    for (auto& row : cells)
        for (auto& cell : row)
            cell.evaporate();
}

bool Grid::isValidPosition(const Position& pos) const
{
    return pos.getX() >= 0 && pos.getX() < width &&
           pos.getY() >= 0 && pos.getY() < height;
}
