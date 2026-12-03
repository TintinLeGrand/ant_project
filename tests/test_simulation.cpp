#include <gtest/gtest.h>
#include <sstream>
#include <string>

#include "../src/engine/evolution_logger.hpp"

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