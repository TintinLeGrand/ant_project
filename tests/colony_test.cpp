#include <gtest/gtest.h>

#include "engine/simulation.hpp"
#include "models/ants/ant_role.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

TEST(ColonyTests, ColonyConstructorTests)
{
    const Colony colony(Position(2, 3), 50);

    EXPECT_EQ(colony.getCenter(), Position(2, 3));
    EXPECT_EQ(colony.getFoodStock(), 50);
    EXPECT_TRUE(colony.getMembers().empty());
}

TEST(ColonyTests, ColonyDepositAndConsumeFoodTests)
{
    Colony colony(Position(0, 0), 10);

    colony.depositFood(15);
    EXPECT_EQ(colony.getFoodStock(), 25);

    EXPECT_TRUE(colony.consumeFood(20));
    EXPECT_EQ(colony.getFoodStock(), 5);

    EXPECT_FALSE(colony.consumeFood(10));
    EXPECT_EQ(colony.getFoodStock(), 5);
}

TEST(ColonyTests, QueenAliveAndPopulationTracking)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10);
    colony.initialize(grid, config);

    EXPECT_TRUE(colony.isQueenAlive());
    EXPECT_EQ(colony.getTotalPopulation(), 1u);
    EXPECT_EQ(colony.getCountByRole(AntRole::QUEEN), 1u);
    EXPECT_EQ(colony.getCountByRole(AntRole::WORKER), 0u);
    EXPECT_EQ(colony.getCountByRole(AntRole::SCOUT), 0u);
    EXPECT_EQ(colony.getCountByRole(AntRole::SOLDIER), 0u);
}

TEST(ColonyTests, SpawnAntAddsMemberAndUpdatesRoleCount)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10);
    colony.initialize(grid, config);

    const size_t before = colony.getTotalPopulation();
    colony.spawnAnt(AntRole::SCOUT, Position(10, 10), 8760, config);

    EXPECT_EQ(colony.getTotalPopulation(), before + 1);
    EXPECT_EQ(colony.getCountByRole(AntRole::SCOUT), 1u);
}

TEST(ColonyTests, SpawnSlaverAndRescueLarvae)
{
    Colony colony(Position(10, 10), 10);

    colony.spawnSlaver(Position(0, 0), 8760);
    EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 1u);

    colony.rescueLarvae(2);
    EXPECT_NO_THROW(colony.rescueLarvae(2));
}

TEST(ColonyTests, StepAllAdvancesColonyWithoutError)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10);
    colony.initialize(grid, config);

    EXPECT_NO_THROW(colony.stepAll(grid, config, 1));
    EXPECT_TRUE(colony.isQueenAlive());
}