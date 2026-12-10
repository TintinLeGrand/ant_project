#include <gtest/gtest.h>

#include "models/ant_role.hpp"
#include "models/cell.hpp"
#include "models/grid.hpp"
#include "models/position.hpp"
#include "models/queen.hpp"
#include "models/worker.hpp"
#include "models/worker_stage.hpp"
#include "models/scout.hpp"
#include "models/soldier.hpp"

class Colony {};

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
    Colony colony;

    queen.step(grid, colony);
    EXPECT_EQ(queen.getAgeHours(), 1);
    EXPECT_TRUE(queen.isAlive());

    queen.step(grid, colony);
    EXPECT_EQ(queen.getAgeHours(), 2);
    EXPECT_FALSE(queen.isAlive());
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
    Colony colony;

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
    Colony colony;

    for (int h = 0; h < 2 * 24; ++h) {
        EXPECT_TRUE(scout.isMinor());
        scout.step(grid, colony);
    }

    EXPECT_EQ(scout.getAgeHours(), 48);
    EXPECT_FALSE(scout.isMinor());
    EXPECT_TRUE(scout.isAlive());
}






class Slaver {};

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
    Colony colony;

    soldier.step(grid, colony);
    EXPECT_EQ(soldier.getAgeHours(), 1);
    EXPECT_TRUE(soldier.isAlive());
    EXPECT_TRUE(grid.isValidPosition(soldier.getPosition()));
}

TEST(SoldierTest, FightSlaverDoesNotCrashWhenAlive) {
    const Position start{10, 10};
    const Position center{10, 10};
    Soldier soldier(32, start, center, 8760);
    Slaver enemy;

    EXPECT_NO_THROW(soldier.fightSlaver(enemy));
    EXPECT_TRUE(soldier.isAlive());
}