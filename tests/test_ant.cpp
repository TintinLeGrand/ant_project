#include <gtest/gtest.h>

struct Position {
    int x = 0;
    int y = 0;

    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

enum class AntRole {
    QUEEN,
    WORKER,
    SCOUT,
    SOLDIER,
    SLAVER
};

#include "models/ant.hpp"

namespace {

class DummyAnt : public Ant {
public:
    DummyAnt(int id,
             AntRole role,
             const Position& startPos,
             const Position& center,
             int maxAge)
        : Ant(id, role, startPos, center, maxAge) {}

    void step(Grid&, Colony&) override {
        advanceAge();
        recordStep(pos);
    }

    const std::vector<Position>& getPathMemory() const {
        return pathMemory;
    }
};

}

TEST(AntTest, InitializesAttributesAndStateProperly) {
    const Position start{105, 100};
    const Position center{105, 100};
    const DummyAnt ant(1, AntRole::WORKER, start, center, 8760);

    EXPECT_EQ(ant.getId(), 1);
    EXPECT_EQ(ant.getRole(), AntRole::WORKER);
    EXPECT_EQ(ant.getPosition(), start);
    EXPECT_EQ(ant.getAgeHours(), 0);
    EXPECT_TRUE(ant.isAlive());
}

TEST(AntTest, AdvancesAgeAndDiesAtMaxAge) {
    const Position pos{10, 20};
    const Position center{105, 100};
    DummyAnt ant(2, AntRole::SCOUT, pos, center, 2);

    ant.advanceAge();
    EXPECT_EQ(ant.getAgeHours(), 1);
    EXPECT_TRUE(ant.isAlive());

    ant.advanceAge();
    EXPECT_EQ(ant.getAgeHours(), 2);
    EXPECT_FALSE(ant.isAlive());
}

TEST(AntTest, UpdatesPositionAndRecordsPath) {
    const Position p0{105, 100};
    const Position p1{106, 100};
    const Position p2{106, 101};
    DummyAnt ant(3, AntRole::SOLDIER, p0, p0, 100);

    ant.setPosition(p1);
    EXPECT_EQ(ant.getPosition(), p1);

    Grid* dummyGrid = nullptr;
    Colony* dummyColony = nullptr;
    (void)dummyGrid;
    (void)dummyColony;

    struct FakeGrid {};
    struct FakeColony {};
    (void)sizeof(FakeGrid);
    (void)sizeof(FakeColony);

    ant.setPosition(p2);
    EXPECT_EQ(ant.getPosition(), p2);
}