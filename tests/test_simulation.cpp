#include <gtest/gtest.h>
#include <sstream>
#include <string>

#include "../src/engine/evolution_logger.hpp"
#include "ui/renderer.hpp"
#include "engine/simulation.hpp"

TEST(ConsoleViewerTest, RendersHourAndDayToStreamAndStaysOpen) {
    std::ostringstream out;
    ConsoleViewer viewer(24, out);

    EXPECT_TRUE(viewer.isOpen());

    viewer.render(12, 100);
    EXPECT_TRUE(out.str().empty());

    viewer.render(24, 100);
    EXPECT_NE(out.str().find("24"), std::string::npos);
    EXPECT_NE(out.str().find("1"), std::string::npos);
}

TEST(EvolutionLoggerTest, WritesHeaderAndStepLineToStream) {
    std::ostringstream out;
    EvolutionLogger logger(out);

    logger.writeHeader();
    logger.logStep(24, 15, 2.5, 120.0);

    const std::string expected =
        "# hour day population food_stock total_pheromones\n"
        "24 1 15 2.5 120\n";
    EXPECT_EQ(out.str(), expected);
}


TEST(SimulatorTest, AdvancesHourByHourAndLogsEachStep) {
    SimulationConfig cfg;
    cfg.queenLifespanYears = 1; // 8760 heures max

    std::ostringstream logOut;
    EvolutionLogger logger(logOut);
    Simulator sim(cfg, logger);

    EXPECT_EQ(sim.getCurrentHour(), 0);

    sim.stepHour();
    sim.stepHour();

    EXPECT_EQ(sim.getCurrentHour(), 2);
    EXPECT_NE(logOut.str().find("\n1 0 "), std::string::npos);
    EXPECT_NE(logOut.str().find("\n2 0 "), std::string::npos);
}

TEST(SimulatorTest, SchedulesSlaverBetweenMinAndMaxDays) {
    SimulationConfig cfg;
    cfg.slaverMinIntervalDays = 5;
    cfg.slaverMaxIntervalDays = 10;

    std::ostringstream logOut;
    EvolutionLogger logger(logOut);
    Simulator sim(cfg, logger, 42); // graine fixe pour un test déterministe

    int slaverSpawns = 0;
    for (int h = 0; h < 24 * 10; ++h) {
        if (sim.stepHour()) {
            ++slaverSpawns;
        }
    }

    EXPECT_GE(slaverSpawns, 1);
    EXPECT_LE(slaverSpawns, 2);
}

TEST(SimulatorTest, RunStopsAtMaxQueenLifespan) {
    SimulationConfig cfg;
    cfg.queenLifespanYears = 1;
    cfg.daysPerYear = 2; // 48 heures au total pour un test rapide

    std::ostringstream logOut;
    std::ostringstream viewOut;
    EvolutionLogger logger(logOut);
    ConsoleViewer viewer(24, viewOut);
    Simulator sim(cfg, logger);

    sim.run(&viewer);

    EXPECT_EQ(sim.getCurrentHour(), 48);
    EXPECT_NE(viewOut.str().find("[Hour 48 | Day 2]"), std::string::npos);
}