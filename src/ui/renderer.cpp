#include "renderer.hpp"

#include <iostream>

ConsoleViewer::ConsoleViewer(int renderEveryNHours) : renderEveryNHours_(renderEveryNHours > 0 ? renderEveryNHours : 1) {}

void ConsoleViewer::render(const Grid& grid, int currentHour) {

    if (currentHour % renderEveryNHours_ != 0) {
        return;
    }

    std::cout << "[Heure " << currentHour << " | Jour " << (currentHour / 24) << "] Grille " << grid.getWidth() << "x" << grid.getHeight() << "\n";
}

#ifdef USE_SFML

SfmlViewer::SfmlViewer(int gridWidth, int gridHeight, int cellSize) : cellSize_(cellSize), window_(sf::VideoMode(static_cast<unsigned int>(gridWidth * cellSize), static_cast<unsigned int>(gridHeight * cellSize)), "Simulation Colonie de Fourmis") { 
    window_.setFramerateLimit(60);
}

void SfmlViewer::render(const Grid& grid, int currentHour) {
    sf::Event event{};

    while (window_.pollEvent(event)) {

        if (event.type == sf::Event::Closed) {
            window_.close();
        }
    }

    if (!window_.isOpen()) {
        return;
    }

    window_.clear(sf::Color::White);

    // TODO : dessiner cases (obstacles, nourriture, colonie, niveau de phéromones) et la position des fourmis

    (void)grid;

    (void)currentHour;
    
    window_.display();
}

#endif
