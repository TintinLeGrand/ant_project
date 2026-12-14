#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "engine/simulation.hpp"
#include "ui/renderer.hpp"

namespace {

std::string readAllFile(const std::string& path) {
    std::ifstream ifs(path);
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

class CustomViewer : public IViewer {
public:
    void render(const Grid&, int) override {
        ++renderCount;
        if (stopAfterRenders > 0 && renderCount >= stopAfterRenders) {
            open = false;
        }
    }

    bool isOpen() const override {
        return open;
    }

    int renderCount = 0;
    int stopAfterRenders = 0;
    bool open = true;
};

}

TEST(EvolutionLoggerTest, CreatesFileWithHeaderAndLogsGridMetrics) {
    const std::string logPath = "build/test_evolution_logger.txt";
    std::remove(logPath.c_str());

    {
        EvolutionLogger logger(logPath);
        logger.writeHeader();
        logger.logStep(24, 0, 0.0, 0.0);
    }

    const std::string content = readAllFile(logPath);
    EXPECT_NE(content.find("# hour day"), std::string::npos);
    EXPECT_NE(content.find("\n24 1 "), std::string::npos);

    std::remove(logPath.c_str());
}

TEST(EvolutionLoggerTest, ThrowsWhenLogFileCannotBeOpened) {
    EXPECT_THROW(EvolutionLogger("/nonexistent_dir_ant_project/evolution.txt"), std::runtime_error);
}

TEST(ConsoleViewerTest, IsOpenByDefaultAndRespectsPeriod) {
    ConsoleViewer viewer(24);
    const Grid grid(5, 5);

    EXPECT_TRUE(viewer.isOpen());
    EXPECT_NO_THROW(viewer.render(grid, 12));
    EXPECT_NO_THROW(viewer.render(grid, 24));
}

TEST(SimulatorTest, StepHourAdvancesTimeAndLogs) {
    const std::string logPath = "build/test_sim_step.txt";
    std::remove(logPath.c_str());

    {
        SimulationConfig cfg;
        cfg.gridWidth = 5;
        cfg.gridHeight = 5;
        cfg.obstacleCoverage = 0.0;
        cfg.smallFoodCoverage = 0.0;
        cfg.largeFoodStockCount = 0;

        Simulator sim(cfg, logPath);
        EXPECT_EQ(sim.getCurrentHour(), 0);

        sim.stepHour();
        sim.stepHour();
        EXPECT_EQ(sim.getCurrentHour(), 2);
    }

    const std::string content = readAllFile(logPath);
    EXPECT_NE(content.find("# hour day population food_stock total_pheromones\n0 0 1 2 0\n"), std::string::npos);
    EXPECT_NE(content.find("\n1 0 1 2 0\n"), std::string::npos);
    EXPECT_NE(content.find("\n2 0 1 2 0\n"), std::string::npos);

    std::remove(logPath.c_str());
}

TEST(SimulatorTest, QueenInitialStateAndLifespanUseConfiguredHours) {
    const std::string logPath = "build/test_sim_queen.txt";
    SimulationConfig cfg;
    cfg.gridWidth = 1;
    cfg.gridHeight = 1;
    cfg.obstacleCoverage = 0;
    cfg.smallFoodCoverage = 0;
    cfg.largeFoodStockCount = 0;
    cfg.queenLifespanYears = 1;
    cfg.daysPerYear = 1;
    cfg.hoursPerDay = 2;
    cfg.seed = 0;
    {
        Simulator sim(cfg, logPath);
        const Colony& colony = sim.getColony();
        EXPECT_TRUE(colony.isQueenAlive());
        EXPECT_EQ(colony.getCountByRole(AntRole::QUEEN), 1u);
        EXPECT_EQ(colony.getCenter(), Position(0, 0));
        EXPECT_EQ(colony.getTotalPopulation(), 1u);
        EXPECT_DOUBLE_EQ(colony.getFoodStock(), 2.0);
        EXPECT_EQ(sim.getGrid().getCell(Position(0, 0)).getType(), CellType::COLONY);
        EXPECT_NE(readAllFile(logPath).find("\n0 0 1 2 0\n"), std::string::npos);
        sim.stepHour();
        EXPECT_EQ(sim.getCurrentHour(), 1);
        EXPECT_TRUE(colony.isQueenAlive());
        sim.run();
        EXPECT_EQ(sim.getCurrentHour(), 2);
        EXPECT_FALSE(colony.isQueenAlive());
        EXPECT_EQ(colony.getTotalPopulation(), 0u);
        EXPECT_NE(readAllFile(logPath).find("\n2 1 0 2 0\n"), std::string::npos);
        sim.stepHour();
        EXPECT_EQ(sim.getCurrentHour(), 2);
    }
    std::remove(logPath.c_str());
}

TEST(EvolutionLoggerTest, ConfiguredDayLengthAndInvalidDayLength) {
    std::ostringstream output;
    EvolutionLogger logger(output);
    logger.logStep(10, 1, 2.0, 3.0, 5);
    EXPECT_EQ(output.str(), "10 2 1 2 3\n");
    EXPECT_THROW(logger.logStep(1, 1, 2.0, 3.0, 0), std::invalid_argument);
}

TEST(SimulatorTest, RunStopsWhenViewerCloses) {
    const std::string logPath = "build/test_sim_viewer_stop.txt";
    std::remove(logPath.c_str());

    SimulationConfig cfg;
    cfg.gridWidth = 5;
    cfg.gridHeight = 5;
    cfg.obstacleCoverage = 0.0;
    cfg.smallFoodCoverage = 0.0;
    cfg.largeFoodStockCount = 0;
    cfg.queenLifespanYears = 1;
    cfg.daysPerYear = 10;
    cfg.hoursPerDay = 24;

    Simulator sim(cfg, logPath);
    CustomViewer viewer;
    viewer.stopAfterRenders = 3;

    sim.run(&viewer);

    EXPECT_EQ(sim.getCurrentHour(), 3);
    EXPECT_EQ(viewer.renderCount, 3);
    EXPECT_FALSE(viewer.isOpen());

    std::remove(logPath.c_str());
}