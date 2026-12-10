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

SfmlViewer::SfmlViewer(int gridWidth, int gridHeight, int cellSize)
    : cellSize_(cellSize),
      window_(sf::VideoMode({static_cast<unsigned int>(gridWidth * cellSize), static_cast<unsigned int>(gridHeight * cellSize)}), "Simulation Colonie de Fourmis") {

    window_.setFramerateLimit(60);

    textures_.emplace(CellType::EMPTY,    sf::Texture("assets/cells/EMPTY.png"));
    textures_.emplace(CellType::FOOD,     sf::Texture("assets/cells/FOOD.png"));
    textures_.emplace(CellType::NEST,     sf::Texture("assets/cells/NEST.png"));
    textures_.emplace(CellType::OBSTACLE, sf::Texture("assets/cells/OBSTACLE.png"));
}

void SfmlViewer::render(const Grid& grid, int currentHour) {
    while (const auto event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
        }
    }

    if (!window_.isOpen()) {
        return;
    }

    window_.setTitle("Simulation Colonie de Fourmis - Heure " + std::to_string(currentHour));
    window_.clear(sf::Color::White);

    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            const sf::Texture& tex = textures_.at(grid.getCell(Position(x, y)).getType());
            sf::Sprite sprite(tex);

            auto texSize = tex.getSize();
            sprite.setScale({
                static_cast<float>(cellSize_) / texSize.x,
                static_cast<float>(cellSize_) / texSize.y
            });
            sprite.setPosition({
                static_cast<float>(x * cellSize_),
                static_cast<float>(y * cellSize_)
            });

            window_.draw(sprite);
        }
    }

    window_.display();
}

#endif
