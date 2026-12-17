#ifndef ANT_PROJECT_ENGINE_MAP_GENERATOR_HPP
#define ANT_PROJECT_ENGINE_MAP_GENERATOR_HPP

#include <random>

#include "../config.hpp"
#include "../models/grid.hpp"

// Même configuration et même état du générateur => même terrain.
Grid generateMap(const SimulationConfig& config, std::mt19937& rng);

#endif
