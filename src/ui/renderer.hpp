#ifndef ANT_PROJECT_UI_RENDERER_HPP
#define ANT_PROJECT_UI_RENDERER_HPP

#include "../engine/simulation.hpp"

class ConsoleViewer : public IViewer {

    public:
        explicit ConsoleViewer(int renderEveryNHours = 24);

        void render(const Grid& grid, int currentHour) override;

        bool isOpen() const override { 
            return open_; 
        }

    private:
        int renderEveryNHours_;

        bool open_ = true;
};

#ifdef USE_SFML
#include <SFML/Graphics.hpp>
#include <map>

class SfmlViewer : public IViewer {
    public:
        SfmlViewer(int gridWidth, int gridHeight, int cellSize = 32);

        void render(const Grid& grid, int currentHour) override;

        bool isOpen() const override {
            return window_.isOpen();
        }

    private:
        int cellSize_;

        sf::RenderWindow window_;
        std::map<CellType, sf::Texture> textures_;
};

#endif

#endif
