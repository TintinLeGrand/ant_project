#include "simulation.hpp"

#include <iostream>
#include <stdexcept>
#include "../models/cell.hpp"

EvolutionLogger::EvolutionLogger(const std::string& filename)

    : outputFile_(filename, std::ios::out | std::ios::trunc) {

    if (!outputFile_.is_open()) {
        throw std::runtime_error("erreur ouverture fichier log : " + filename);
    }

    writeHeader();
}

EvolutionLogger::~EvolutionLogger() {

    if (outputFile_.is_open()) {
        outputFile_.flush();
    }
}

void EvolutionLogger::writeHeader() {
    outputFile_ << "# hour day total_ants workers scouts soldiers slavers colony_food total_pheromones\n";
}

void EvolutionLogger::logStep(int hour, const Grid& grid) {

    if (!outputFile_.is_open()) {
        return;
    }

    double totalFoodOnGrid = 0.0;
    
    double totalPheromones = 0.0;
    
    size_t exploredCells = 0;

    for (int y = 0; y < grid.getHeight(); ++y) {
    
        for (int x = 0; x < grid.getWidth(); ++x) {
    
            const Cell& cell = grid.at(x, y); // à adapter selon la méthode d'accès de Grid
    
            totalFoodOnGrid += cell.getFoodAmount();
    
            totalPheromones += cell.getPheromoneLevel();
    
            if (cell.isExplored()) {
                ++exploredCells;
            }
        }
    }

    const int day = hour / 24;

    // TODO : remplacer les 0 provisoires par les vraies métriques de Colony dès qu'elle existe
    outputFile_ << hour << " "
                << day << " "
                << 0 << " "                // total_ants
                << 0 << " "                // workers
                << 0 << " "                // scouts
                << 0 << " "                // soldiers
                << 0 << " "                // slavers
                << 0.0 << " "              // nest_food_stock
                << totalFoodOnGrid << " "  // terrain_food
                << totalPheromones << " "  // total_pheromones
                << exploredCells << "\n";
}

Simulator::Simulator(const SimulationConfig& config, const std::string& logPath) : config_(config), grid_(config_.gridWidth, config_.gridHeight), logger_(logPath), currentHour_(0), rng_(std::random_device{}()) {
    nextSlaverHour_ = computeNextSlaverHour();
}

int Simulator::computeNextSlaverHour() const {

    std::uniform_int_distribution<int> daysDist(config_.slaverMinIntervalDays, config_.slaverMaxIntervalDays);

    return currentHour_ + daysDist(rng_) * config_.hoursPerDay;
}

void Simulator::stepHour() {
    ++currentHour_;

    // TODO : appeler colony.stepHour(grid_, config_, currentHour_)
    if (currentHour_ % config_.hoursPerDay == 0) {
        // TODO : events (naissances, consommation, reset compteurs)
    }

    if (currentHour_ >= nextSlaverHour_) {

        // TODO : esclavagiste dans un coin
        nextSlaverHour_ = computeNextSlaverHour();
    }

    // TODO : appeler grid_.updatePheromones(...)
    logger_.logStep(currentHour_, grid_);
}

void Simulator::run(IViewer* viewer) {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;

    while (currentHour_ < maxHours) {
        
        if (viewer != nullptr && !viewer->isOpen()) {
            break;
        }

        stepHour();

        if (viewer != nullptr) {
            viewer->render(grid_, currentHour_);
        }
    }
}