#include <gtest/gtest.h>
#include "models/grid.hpp"

TEST(GridTests, GridConstructorTests)
{
    const Grid grid(5, 3);

    EXPECT_EQ(grid.getWidth(), 5);
    EXPECT_EQ(grid.getHeight(), 3);
}

TEST(GridTests, GridGetterSetterTests)
{
    Grid grid(4, 4);

    grid.setWidth(10);
    EXPECT_EQ(grid.getWidth(), 10);

    grid.setHeight(7);
    EXPECT_EQ(grid.getHeight(), 7);
}

TEST(GridTests, GridGetCellTests)
{
    const Grid grid(5, 5);

    const Cell &cell = grid.getCell(Position(2, 3));
    EXPECT_EQ(cell.getType(), CellType::EMPTY);
    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 0.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
    EXPECT_FALSE(cell.isExplored());
}

TEST(GridTests, GridSetCellTests)
{
    Grid grid(5, 5);
    Cell foodCell(CellType::FOOD);
    foodCell.addFoodAmount(42.0);

    grid.setCell(Position(1, 1), foodCell);

    const Cell &retrieved = grid.getCell(Position(1, 1));
    EXPECT_EQ(retrieved.getType(), CellType::FOOD);
    EXPECT_DOUBLE_EQ(retrieved.getFoodAmount(), 42.0);
}

TEST(GridTests, GridIsValidPositionTests)
{
    const Grid grid(4, 3);

    EXPECT_TRUE(grid.isValidPosition(Position(0, 0)));
    EXPECT_TRUE(grid.isValidPosition(Position(3, 2)));
    EXPECT_TRUE(grid.isValidPosition(Position(2, 1)));

    EXPECT_FALSE(grid.isValidPosition(Position(4, 0)));
    EXPECT_FALSE(grid.isValidPosition(Position(0, 3)));
    EXPECT_FALSE(grid.isValidPosition(Position(-1, 0)));
    EXPECT_FALSE(grid.isValidPosition(Position(0, -1)));
}

TEST(GridTests, GridOutOfBoundsThrowsTests)
{
    Grid grid(3, 3);

    EXPECT_THROW(grid.getCell(Position(5, 5)), std::out_of_range);
    EXPECT_THROW(grid.getCell(Position(-1, 0)), std::out_of_range);
    EXPECT_THROW(grid.setCell(Position(3, 0), Cell()), std::out_of_range);
}

TEST(GridTests, GridUpdatePheromonesTests)
{
    Grid grid(3, 3);

    for (int y = 0; y < grid.getHeight(); ++y)
        for (int x = 0; x < grid.getWidth(); ++x)
            grid.getCell(Position(x, y)).setPheromoneLevel(5.0);

    EXPECT_NO_THROW(grid.updatePheromones());

    for (int y = 0; y < grid.getHeight(); ++y)
        for (int x = 0; x < grid.getWidth(); ++x)
            EXPECT_GE(grid.getCell(Position(x, y)).getPheromoneLevel(), 0.0);
}
