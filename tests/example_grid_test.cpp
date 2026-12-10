#include <gtest/gtest.h>
#include "fixtures/example_grid.hpp"

class ExampleGridTest : public ::testing::Test
{
protected:
    Grid grid = makeExampleGrid();
};

TEST_F(ExampleGridTest, Dimensions)
{
    EXPECT_EQ(grid.getWidth(), 7);
    EXPECT_EQ(grid.getHeight(), 7);
}

TEST_F(ExampleGridTest, NestAt3_3)
{
    EXPECT_EQ(grid.getCell(Position(3, 3)).getType(), CellType::COLONY);
}

TEST_F(ExampleGridTest, ObstaclesRow2)
{
    EXPECT_EQ(grid.getCell(Position(0, 2)).getType(), CellType::OBSTACLE);
    EXPECT_EQ(grid.getCell(Position(1, 2)).getType(), CellType::OBSTACLE);
    EXPECT_EQ(grid.getCell(Position(3, 2)).getType(), CellType::OBSTACLE);
    EXPECT_EQ(grid.getCell(Position(4, 2)).getType(), CellType::OBSTACLE);
    EXPECT_EQ(grid.getCell(Position(5, 2)).getType(), CellType::OBSTACLE);
}

TEST_F(ExampleGridTest, FoodCells)
{
    EXPECT_EQ(grid.getCell(Position(6, 0)).getType(), CellType::FOOD);
    EXPECT_EQ(grid.getCell(Position(4, 1)).getType(), CellType::FOOD);
    EXPECT_EQ(grid.getCell(Position(0, 5)).getType(), CellType::FOOD);
    EXPECT_EQ(grid.getCell(Position(0, 6)).getType(), CellType::FOOD);
    EXPECT_EQ(grid.getCell(Position(1, 6)).getType(), CellType::FOOD);
    EXPECT_EQ(grid.getCell(Position(4, 6)).getType(), CellType::FOOD);
}

TEST_F(ExampleGridTest, EmptyCells)
{
    EXPECT_EQ(grid.getCell(Position(0, 0)).getType(), CellType::EMPTY);
    EXPECT_EQ(grid.getCell(Position(2, 3)).getType(), CellType::EMPTY);
    EXPECT_EQ(grid.getCell(Position(6, 3)).getType(), CellType::EMPTY);
    EXPECT_EQ(grid.getCell(Position(5, 6)).getType(), CellType::EMPTY);
}
