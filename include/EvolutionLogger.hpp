#ifndef EVOLUTION_LOGGER_HPP
#define EVOLUTION_LOGGER_HPP

#include <fstream>
#include <string>

class Grid;
class Colony;

class EvolutionLogger{
    private :
        std::string filename_;
        std::ofstream file_;
    
    public :
        explicit EvolutionLogger(const std::string& filename = "evolution.txt");
        ~EvolutionLogger();

        EvolutionLogger(const EvolutionLogger&) = delete;
        EvolutionLogger& operator = (const EvolutionLogger&) = delete;

        void writeHeader();
        void logStep(int hour, const Grid& grid, const Colony& colony);

};

#endif