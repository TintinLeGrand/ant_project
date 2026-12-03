#include <gtest/gtest.h>
#include <sstream>
#include <string>

#include "../src/engine/evolution_logger.hpp"
#include "ui/renderer.hpp"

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