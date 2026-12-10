#include <gtest/gtest.h>
#include "models/colony.hpp"

TEST(ColonyTests, ColonyConstructorTests)
{
    const Colony colony(Position(2, 3), 50.0, 10);

    EXPECT_EQ(colony.getCenter(), Position(2, 3));
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 50.0);
    EXPECT_EQ(colony.getSize(), 10);
    EXPECT_TRUE(colony.getAnts().empty());
}

TEST(ColonyTests, ColonyCenterGetterSetterTests)
{
    Colony colony(Position(0, 0), 0.0, 1);

    colony.setCenter(Position(5, 8));
    EXPECT_EQ(colony.getCenter(), Position(5, 8));
}

TEST(ColonyTests, ColonyFoodStockGetterSetterTests)
{
    Colony colony(Position(0, 0), 0.0, 1);

    colony.setFoodStock(100.0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 100.0);

    colony.setFoodStock(0.0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.0);
}

TEST(ColonyTests, ColonySizeGetterSetterTests)
{
    Colony colony(Position(0, 0), 0.0, 5);

    colony.setSize(20);
    EXPECT_EQ(colony.getSize(), 20);
}

TEST(ColonyTests, ColonyAddFoodTests)
{
    Colony colony(Position(0, 0), 10.0, 1);

    colony.addFood(15.0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 25.0);

    colony.addFood(5.0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 30.0);
}

TEST(ColonyTests, ColonyConsumeFoodTests)
{
    Colony colony(Position(0, 0), 50.0, 1);

    colony.consumeFood(20.0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 30.0);

    colony.consumeFood(30.0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.0);
}

TEST(ColonyTests, ColonyExpandTests)
{
    Colony colony(Position(0, 0), 0.0, 5);

    colony.expand();
    EXPECT_EQ(colony.getSize(), 6);

    colony.expand();
    EXPECT_EQ(colony.getSize(), 7);
}
