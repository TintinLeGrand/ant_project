#include "ui/renderer.hpp"

#include <exception>
#include <iostream>

int main()
{
    try {
        const SimulationConfig config;
        Simulator simulator(config);
        const Grid& grid = simulator.getGrid();
#ifdef USE_SFML
        SfmlViewer viewer(grid.getWidth(), grid.getHeight());
        while (viewer.isOpen()) {
            viewer.render(grid, simulator.getCurrentHour());
        }
#else
        ConsoleViewer viewer;
        viewer.render(grid, simulator.getCurrentHour());
#endif
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Initialisation impossible : " << error.what() << std::endl;
        return 1;
    }
}
