#ifndef ANT_PROJECT_ENGINE_EVOLUTION_LOGGER_HPP
#define ANT_PROJECT_ENGINE_EVOLUTION_LOGGER_HPP

#include <fstream>
#include <ostream>
#include <string>

class EvolutionLogger {
public:
    explicit EvolutionLogger(std::ostream& out);
    explicit EvolutionLogger(const std::string& filename);
    ~EvolutionLogger();

    EvolutionLogger(const EvolutionLogger&) = delete;
    EvolutionLogger& operator=(const EvolutionLogger&) = delete;

    void writeHeader();
    void logStep(int hour, int population, double foodStock, double totalPheromones, int hoursPerDay = 24);

private:
    std::ofstream fileStream_;
    std::ostream& out_;
};

#endif