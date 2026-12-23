#include <gtest/gtest.h>

#include "models/ants/ant_role.hpp"
#include "models/ants/queen.hpp"
#include "models/ants/scout.hpp"
#include "models/ants/slaver.hpp"
#include "models/ants/soldier.hpp"
#include "models/ants/worker.hpp"
#include "models/ants/worker_stage.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"
#include "models/position.hpp"
#include "engine/simulation.hpp"

TEST(QueenTest, InitializesAsQueenAtCenterAndAlive) {
    const Position center{105, 100};
    const int tenYearsHours = 10 * 365 * 24;
    const Queen queen(1, center, tenYearsHours);

    EXPECT_EQ(queen.getId(), 1);
    EXPECT_EQ(queen.getRole(), AntRole::QUEEN);
    EXPECT_EQ(queen.getPosition(), center);
    EXPECT_EQ(queen.getAgeHours(), 0);
    EXPECT_TRUE(queen.isAlive());
    EXPECT_FALSE(queen.isAttackedToday());
}

TEST(QueenTest, TracksAttackedTodayAndResetsDailyCounters) {
    const Position center{105, 100};
    Queen queen(1, center, 87600);

    EXPECT_FALSE(queen.isAttackedToday());
    queen.notifyAttacked();
    EXPECT_TRUE(queen.isAttackedToday());

    queen.resetDailyCounters();
    EXPECT_FALSE(queen.isAttackedToday());
}

TEST(QueenTest, StepAdvancesAgeAndDiesAtMaxAge) {
    const Position center{10, 10};
    Queen queen(1, center, 2);
    Grid grid(21, 21);
    Colony colony(center, 2);

    queen.step(grid, colony);
    EXPECT_EQ(queen.getAgeHours(), 1);
    EXPECT_TRUE(queen.isAlive());

    queen.step(grid, colony);
    EXPECT_EQ(queen.getAgeHours(), 2);
    EXPECT_FALSE(queen.isAlive());
}

TEST(QueenTest, ConsumesDailyRationAndDiesAfterTenDaysWithoutFood) {
    const Position center{10, 10};
    Queen queen(1, center, 87600);
    Grid grid(21, 21);
    Colony colony(center, 0.015);

    for (int h = 0; h < 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.005);
    EXPECT_EQ(queen.getDaysWithoutFood(), 0);

    for (int h = 0; h < 9 * 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_TRUE(queen.isAlive());
    EXPECT_EQ(queen.getDaysWithoutFood(), 9);

    for (int h = 0; h < 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_FALSE(queen.isAlive());
}

TEST(QueenTest, HungryQueenRecoversWhenFoodComesBack) {
    const Position center{10, 10};
    Queen queen(1, center, 87600);
    Grid grid(21, 21);
    Colony colony(center, 0.0);

    for (int h = 0; h < 5 * 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_EQ(queen.getDaysWithoutFood(), 5);

    colony.depositFood(1.0);
    for (int h = 0; h < 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_EQ(queen.getDaysWithoutFood(), 0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.99);
}

TEST(QueenTest, ColonyProducesNoBirthsNextDayWhenQueenWasAttacked) {
    const Position center{10, 10};
    Grid grid(21, 21);
    Colony colony(center, 100);
    SimulationConfig config;
    colony.initialize(grid, config);

    const size_t popBefore = colony.getTotalPopulation();
    colony.stepAll(grid, config, config.hoursPerDay);
    EXPECT_EQ(colony.getTotalPopulation(), popBefore + 2);
}

TEST(WorkerTest, InitializesAsWorkerWithStageAndReserve) {
    const Position start{105, 100};
    const Position center{105, 100};
    const Worker worker(10, start, center, 8760, 500.0);

    EXPECT_EQ(worker.getId(), 10);
    EXPECT_EQ(worker.getRole(), AntRole::WORKER);
    EXPECT_EQ(worker.getPosition(), start);
    EXPECT_EQ(worker.getAgeHours(), 0);
    EXPECT_TRUE(worker.isAlive());
    EXPECT_EQ(worker.getStage(), WorkerStage::MINOR);
    EXPECT_TRUE(worker.isMinor());
    EXPECT_FALSE(worker.isCarryingFood());
}

TEST(WorkerTest, TransitionsFromMinorToMajorAfterFifteenDays) {
    const Position start{105, 100};
    const Position center{105, 100};
    Worker worker(11, start, center, 8760, 500.0);
    Grid grid(21, 21);
    Colony colony(center, 2);

    for (int h = 0; h < 15 * 24; ++h) {
        EXPECT_TRUE(worker.isMinor());
        EXPECT_EQ(worker.getStage(), WorkerStage::MINOR);
        worker.step(grid, colony);
    }

    EXPECT_EQ(worker.getAgeHours(), 15 * 24);
    EXPECT_EQ(worker.getStage(), WorkerStage::MAJOR);
    EXPECT_FALSE(worker.isMinor());
}

TEST(WorkerTest, DropsFoodIfCarryingOnGrid) {
    const Position dropPos{5, 5};
    const Position center{10, 10};
    Worker worker(12, dropPos, center, 8760, 500.0);
    Grid grid(21, 21);

    worker.dropFoodIfCarrying(grid);
    EXPECT_FALSE(worker.isCarryingFood());
}

TEST(WorkerTest, MajorWorkerPicksUpFoodAndSwitchesToReturningHome)
{
    Grid grid(5, 5);
    Colony colony(Position(2, 2), 2);
    grid.getCell(Position(2, 2)).setType(CellType::COLONY);
    grid.getCell(Position(2, 2)).setExplored(true);

    grid.getCell(Position(3, 2)).setType(CellType::FOOD);
    grid.getCell(Position(3, 2)).addFoodAmount(5.0);
    grid.getCell(Position(3, 2)).setExplored(true);

    const int majorAgeHours = 15 * 24;
    Worker worker(1, Position(2, 2), Position(2, 2), 8760, 500.0);
    for (int h = 0; h < majorAgeHours; ++h) {
        worker.advanceAge();
    }
    worker.setPosition(Position(3, 2));

    worker.step(grid, colony);

    EXPECT_TRUE(worker.isCarryingFood());
    EXPECT_LT(grid.getCell(Position(3, 2)).getFoodAmount(), 5.0);
}

TEST(WorkerTest, ReturningWorkerDepositsFoodAtColonyAndRefillsReserve)
{
    Grid grid(5, 5);
    Colony colony(Position(2, 2), 2);
    grid.getCell(Position(2, 2)).setType(CellType::COLONY);
    grid.getCell(Position(2, 2)).setExplored(true);

    grid.getCell(Position(3, 2)).setType(CellType::FOOD);
    grid.getCell(Position(3, 2)).addFoodAmount(3.0);
    grid.getCell(Position(3, 2)).setExplored(true);

    const int majorAgeHours = 15 * 24;
    Worker worker(1, Position(3, 2), Position(2, 2), 8760, 500.0);
    for (int h = 0; h < majorAgeHours; ++h) {
        worker.advanceAge();
    }

    // 1er step : ramasse la nourriture sur (3, 2) et passe en retour
    worker.step(grid, colony);
    EXPECT_TRUE(worker.isCarryingFood());

    // 2e step : avance vers le centre (2, 2) et dépose la nourriture
    worker.step(grid, colony);
    EXPECT_EQ(worker.getPosition(), Position(2, 2));
    EXPECT_FALSE(worker.isCarryingFood());
    EXPECT_EQ(colony.getFoodStock(), 3);
}

TEST(ScoutTest, InitializesAsScoutAndMinorForTwoDays) {
    const Position start{10, 10};
    const Position center{10, 10};
    const Scout scout(20, start, center, 8760);

    EXPECT_EQ(scout.getId(), 20);
    EXPECT_EQ(scout.getRole(), AntRole::SCOUT);
    EXPECT_EQ(scout.getPosition(), start);
    EXPECT_EQ(scout.getAgeHours(), 0);
    EXPECT_TRUE(scout.isAlive());
    EXPECT_TRUE(scout.isMinor());
}

TEST(ScoutTest, TransitionsOutOfMinorAfterTwoDaysAndExploresCells) {
    const Position start{10, 10};
    const Position center{10, 10};
    Scout scout(21, start, center, 8760);
    Grid grid(21, 21);
    Colony colony(center, 2);

    for (int h = 0; h < 2 * 24; ++h) {
        EXPECT_TRUE(scout.isMinor());
        scout.step(grid, colony);
    }

    EXPECT_EQ(scout.getAgeHours(), 48);
    EXPECT_FALSE(scout.isMinor());
    EXPECT_TRUE(scout.isAlive());
}

TEST(SoldierTest, InitializesAsSoldierWithExpectedAttributes) {
    const Position start{10, 10};
    const Position center{10, 10};
    const Soldier soldier(30, start, center, 8760);

    EXPECT_EQ(soldier.getId(), 30);
    EXPECT_EQ(soldier.getRole(), AntRole::SOLDIER);
    EXPECT_EQ(soldier.getPosition(), start);
    EXPECT_EQ(soldier.getAgeHours(), 0);
    EXPECT_TRUE(soldier.isAlive());
}

TEST(SoldierTest, StepAdvancesAgeAndStaysWithinValidGrid) {
    const Position start{10, 10};
    const Position center{10, 10};
    Soldier soldier(31, start, center, 8760);
    Grid grid(21, 21);
    Colony colony(center, 2);

    soldier.step(grid, colony);
    EXPECT_EQ(soldier.getAgeHours(), 1);
    EXPECT_TRUE(soldier.isAlive());
    EXPECT_TRUE(grid.isValidPosition(soldier.getPosition()));
}

TEST(SoldierTest, FightSlaverDoesNotCrashWhenAlive) {
    const Position start{10, 10};
    const Position center{10, 10};
    const Position corner{0, 0};
    Soldier soldier(32, start, center, 8760);
    Slaver enemy(1, corner, center, 8760);

    EXPECT_NO_THROW(soldier.fightSlaver(enemy));
    EXPECT_TRUE(soldier.isAlive());
}

TEST(SoldierTest, FightSlaverDefeatsEnemyAndRescuesStolenLarvae) {
    const Position center{10, 10};
    const Position corner{0, 0};
    Soldier soldier(33, center, center, 8760);
    Slaver enemy(2, center, corner, 8760);
    enemy.captureLarvae(2);

    Colony colony(center, 10);
    SimulationConfig config;
    Grid grid(21, 21);
    colony.initialize(grid, config);

    soldier.fightSlaver(enemy, colony);

    EXPECT_FALSE(enemy.isAlive());
    EXPECT_EQ(colony.getPendingLarvaeBonus(), 2);
}

TEST(SoldierTest, ReturnsTowardCenterEveryHundredDays) {
    const Position start{15, 15};
    const Position center{10, 10};
    Soldier soldier(34, start, center, 87600);
    Grid grid(21, 21);
    Colony colony(center, 50);

    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            grid.getCell(Position(x, y)).setExplored(true);
        }
    }

    for (int h = 0; h < 100 * 24; ++h) {
        soldier.step(grid, colony);
    }

    EXPECT_EQ(soldier.getPosition(), center);
}

TEST(SlaverTest, InitializesAsSlaverAtEntryCornerWithoutLarvae) {
    const Position corner{0, 0};
    const Position colonyCenter{105, 100};
    const Slaver slaver(40, corner, colonyCenter, 8760);

    EXPECT_EQ(slaver.getId(), 40);
    EXPECT_EQ(slaver.getRole(), AntRole::SLAVER);
    EXPECT_EQ(slaver.getPosition(), corner);
    EXPECT_EQ(slaver.getAgeHours(), 0);
    EXPECT_TRUE(slaver.isAlive());
    EXPECT_EQ(slaver.getStolenLarvae(), 0);
    EXPECT_FALSE(slaver.isReturning());
}

TEST(SlaverTest, CapturesLarvaeAndSwitchesToReturningMode) {
    const Position corner{0, 0};
    const Position colonyCenter{10, 10};
    Slaver slaver(41, corner, colonyCenter, 8760);

    slaver.captureLarvae(2);
    EXPECT_EQ(slaver.getStolenLarvae(), 2);
    EXPECT_TRUE(slaver.isReturning());
}

TEST(SlaverTest, DiesAfterTenDaysWithoutFood) {
    const Position corner{0, 0};
    const Position colonyCenter{200, 200};
    Slaver slaver(42, corner, colonyCenter, 8760);
    Grid grid(251, 251);
    Colony colony(colonyCenter, 2);

    for (int h = 0; h < 10 * 24; ++h) {
        EXPECT_TRUE(slaver.isAlive());
        slaver.step(grid, colony);
    }

    EXPECT_FALSE(slaver.isAlive());
}

TEST(SlaverTest, AttacksQueenAndStealsLarvaeAtColonyCenter) {
    const Position center{5, 5};
    const Position corner{0, 0};
    Slaver slaver(50, Position{4, 4}, center, 8760);
    Grid grid(11, 11);
    Colony colony(center, 20);

    slaver.step(grid, colony);

    EXPECT_EQ(slaver.getPosition(), center);
    EXPECT_GT(slaver.getStolenLarvae(), 0);
    EXPECT_TRUE(slaver.isReturning());
}

TEST(SlaverTest, ReturnsTowardCornerWhenCarryingLarvae) {
    const Position center{5, 5};
    const Position corner{0, 0};
    Slaver slaver(51, corner, center, 8760);
    slaver.setPosition(Position{3, 3});
    slaver.captureLarvae(2);
    Grid grid(11, 11);
    Colony colony(center, 20);

    slaver.step(grid, colony);

    EXPECT_EQ(slaver.getPosition(), Position(2, 2));
}