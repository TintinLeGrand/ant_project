#include "evolution_logger.hpp"

#include <stdexcept>

EvolutionLogger::EvolutionLogger(std::ostream& out)
    : fileStream_(), out_(out) {
}

EvolutionLogger::EvolutionLogger(const std::string& filename)
    : fileStream_(filename, std::ios::out | std::ios::trunc), out_(fileStream_) {
    if (!fileStream_.is_open()) {
        throw std::runtime_error("impossible d'ouvrir le fichier de log: " + filename);
    }
}

EvolutionLogger::~EvolutionLogger() {
    if (fileStream_.is_open()) {
        fileStream_.flush();
    }
}

void EvolutionLogger::writeHeader() {
    out_ << "# hour day population food_stock total_pheromones\n";
}

void EvolutionLogger::logStep(int hour, int population, double foodStock, double totalPheromones) {
    const int day = hour / 24;
    out_ << hour << " "
         << day << " "
         << population << " "
         << foodStock << " "
         << totalPheromones << "\n";
}