#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

#include "engine/map_generator.hpp"

namespace {

std::vector<std::vector<Position>> components(const Grid& grid, CellType type) {
    std::vector<bool> visited(grid.getWidth() * grid.getHeight());
    std::vector<std::vector<Position>> result;
    const auto index = [&grid](const Position& p) { return p.getY() * grid.getWidth() + p.getX(); };
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            const Position start(x, y);
            if (visited[index(start)] || grid.getCell(start).getType() != type) {
                continue;
            }
            result.push_back({start});
            visited[index(start)] = true;
            auto& block = result.back();
            for (std::size_t i = 0; i < block.size(); ++i) {
                const int px = block[i].getX(), py = block[i].getY();
                for (const Position& next : {Position(px - 1, py), Position(px + 1, py),
                                              Position(px, py - 1), Position(px, py + 1)}) {
                    if (grid.isValidPosition(next) && !visited[index(next)] && grid.getCell(next).getType() == type) {
                        visited[index(next)] = true;
                        block.push_back(next);
                    }
                }
            }
        }
    }
    return result;
}

void expectTerrain(const Grid& grid, const SimulationConfig& config) {
    EXPECT_EQ(grid.getWidth(), config.gridWidth);
    EXPECT_EQ(grid.getHeight(), config.gridHeight);
    const Position center(config.gridWidth / 2, config.gridHeight / 2);
    const auto nests = components(grid, CellType::COLONY);
    ASSERT_EQ(nests.size(), 1u);
    ASSERT_EQ(nests.front().size(), 1u);
    EXPECT_EQ(nests.front().front(), center);
    EXPECT_DOUBLE_EQ(grid.getCell(center).getFoodAmount(), config.initialColonyFood);
    EXPECT_TRUE(grid.getCell(center).isExplored());

    const auto obstacles = components(grid, CellType::OBSTACLE);
    std::array<int, 6> counts{};
    int obstacleCells = 0;
    for (const auto& block : obstacles) {
        ASSERT_GE(block.size(), 1u);
        ASSERT_LE(block.size(), 6u);
        ++counts[block.size() - 1];
        obstacleCells += block.size();
    }
    EXPECT_EQ(obstacleCells, std::llround(config.gridWidth * config.gridHeight * config.obstacleCoverage));
    for (std::size_t i = 0; i < counts.size(); ++i) {
        EXPECT_NEAR(counts[i], obstacles.size() * config.obstacleBlockFractions[i], 2.0);
        if (config.obstacleBlockFractions[i] == 0.0) {
            EXPECT_EQ(counts[i], 0);
        }
    }

    int smallStocks = 0, largeStocks = 0;
    for (const auto& block : components(grid, CellType::FOOD)) {
        if (block.size() == 1 && grid.getCell(block.front()).getFoodAmount() == config.smallFoodUnits) {
            ++smallStocks;
            continue;
        }
        ++largeStocks;
        ASSERT_EQ(block.size(), static_cast<std::size_t>(config.largeFoodStockCells));
        double food = 0.0;
        int minX = grid.getWidth(), minY = grid.getHeight(), maxX = 0, maxY = 0;
        int distance = std::max(grid.getWidth(), grid.getHeight());
        for (const Position& p : block) {
            EXPECT_DOUBLE_EQ(grid.getCell(p).getFoodAmount(), config.largeFoodStockUnits / config.largeFoodStockCells);
            food += grid.getCell(p).getFoodAmount();
            minX = std::min(minX, p.getX());
            maxX = std::max(maxX, p.getX());
            minY = std::min(minY, p.getY());
            maxY = std::max(maxY, p.getY());
            distance = std::min({distance, p.getX(), p.getY(), grid.getWidth() - 1 - p.getX(), grid.getHeight() - 1 - p.getY()});
        }
        EXPECT_NEAR(food, config.largeFoodStockUnits, 1e-8);
        EXPECT_LE(distance, config.foodBorderDistance);
        const int side = static_cast<int>(std::ceil(std::sqrt(config.largeFoodStockCells)));
        EXPECT_LE(maxX - minX + 1, side);
        EXPECT_LE(maxY - minY + 1, side);
    }
    EXPECT_EQ(smallStocks, std::llround(config.gridWidth * config.gridHeight * config.smallFoodCoverage));
    EXPECT_EQ(largeStocks, config.largeFoodStockCount);
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            const Cell& cell = grid.getCell(Position(x, y));
            EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
            if (cell.getType() == CellType::EMPTY || cell.getType() == CellType::OBSTACLE) {
                EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 0.0);
            }
        }
    }
}

SimulationConfig emptyTerrain(int width, int height) {
    SimulationConfig config;
    config.gridWidth = width;
    config.gridHeight = height;
    config.obstacleCoverage = 0.0;
    config.smallFoodCoverage = 0.0;
    config.largeFoodStockCount = 0;
    return config;
}

}

TEST(MapGeneratorTest, DefaultTerrainPreservesAllQuotasAndComponents) {
    const SimulationConfig config;
    std::mt19937 rng(42);
    expectTerrain(generateMap(config, rng), config);
}

TEST(MapGeneratorTest, OddRectanglesAndDifferentSeedsPreserveRoundedQuotas) {
    for (unsigned seed = 0; seed < 12; ++seed) {
        SCOPED_TRACE(seed);
        SimulationConfig config;
        config.gridWidth = 51;
        config.gridHeight = 41;
        config.smallFoodCoverage = 0.003;
        std::mt19937 rng(seed);
        expectTerrain(generateMap(config, rng), config);
    }
}

TEST(MapGeneratorTest, EqualSeedsReproduceTerrainAndDifferentSeedsChangeIt) {
    SimulationConfig config;
    config.gridWidth = 31;
    config.gridHeight = 25;
    std::mt19937 first(314), second(314), third(315);
    const Grid a = generateMap(config, first);
    const Grid b = generateMap(config, second);
    const Grid c = generateMap(config, third);
    bool differs = false;
    for (int y = 0; y < a.getHeight(); ++y) {
        for (int x = 0; x < a.getWidth(); ++x) {
            const Position p(x, y);
            EXPECT_EQ(a.getCell(p).getType(), b.getCell(p).getType());
            EXPECT_DOUBLE_EQ(a.getCell(p).getFoodAmount(), b.getCell(p).getFoodAmount());
            differs = differs || a.getCell(p).getType() != c.getCell(p).getType();
        }
    }
    EXPECT_EQ(first, second);
    EXPECT_TRUE(differs);
}

TEST(MapGeneratorTest, SingleCellAndThinTerrainsWithDisabledResources) {
    for (const auto& dimensions : {Position(1, 1), Position(1, 11), Position(9, 1)}) {
        const auto config = emptyTerrain(dimensions.getX(), dimensions.getY());
        std::mt19937 rng(0);
        expectTerrain(generateMap(config, rng), config);
    }
}

TEST(MapGeneratorTest, CustomStocksAndObstacleSizesAreApplied) {
    SimulationConfig config;
    config.gridWidth = 51;
    config.gridHeight = 41;
    config.obstacleCoverage = 0.15;
    config.obstacleBlockFractions = {0, 1, 0, 0, 0, 0};
    config.smallFoodCoverage = 0.002;
    config.smallFoodUnits = 7;
    config.largeFoodStockCount = 3;
    config.largeFoodStockCells = 4;
    config.largeFoodStockUnits = 200;
    config.foodBorderDistance = 0;
    config.initialColonyFood = 9;
    std::mt19937 rng(8);
    expectTerrain(generateMap(config, rng), config);
}

TEST(MapGeneratorTest, InvalidDimensionsAndFractionsAreRejected) {
    std::mt19937 rng(1);
    for (int invalid : {0, -3, 2, 10}) {
        auto config = emptyTerrain(invalid, 3);
        EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
        config = emptyTerrain(3, invalid);
        EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
    }
    for (double invalid : {-0.1, 1.1, std::numeric_limits<double>::quiet_NaN(),
                            std::numeric_limits<double>::infinity()}) {
        auto config = emptyTerrain(5, 5);
        config.obstacleCoverage = invalid;
        EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
        config = emptyTerrain(5, 5);
        config.smallFoodCoverage = invalid;
        EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
    }
    auto config = emptyTerrain(5, 5);
    config.obstacleBlockFractions.fill(0.0);
    EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
    config.obstacleBlockFractions = {-0.5, 1.5, 0, 0, 0, 0};
    EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
}

TEST(MapGeneratorTest, ImpossibleStockAndObstacleLayoutsFailInsteadOfReturningPartialMaps) {
    std::mt19937 rng(1);
    auto config = emptyTerrain(3, 3);
    config.largeFoodStockCount = 2;
    EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
    config = emptyTerrain(1, 9);
    config.largeFoodStockCount = 1;
    EXPECT_THROW(generateMap(config, rng), std::runtime_error);
    config = emptyTerrain(3, 3);
    config.obstacleCoverage = 8.0 / 9.0;
    config.obstacleBlockFractions = {1, 0, 0, 0, 0, 0};
    EXPECT_THROW(generateMap(config, rng), std::runtime_error);
    config = emptyTerrain(3, 3);
    config.obstacleCoverage = 1.0 / 9.0;
    config.obstacleBlockFractions = {0, 1, 0, 0, 0, 0};
    EXPECT_THROW(generateMap(config, rng), std::invalid_argument);
    config = emptyTerrain(3, 3);
    config.smallFoodCoverage = 8.0 / 9.0;
    EXPECT_THROW(generateMap(config, rng), std::runtime_error);
}
