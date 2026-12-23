#ifndef ANT_PROJECT_UI_RENDERER_HPP
#define ANT_PROJECT_UI_RENDERER_HPP

#include "../engine/simulation.hpp"

#include <iostream>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

class ConsoleViewer : public IViewer {

    public:
        explicit ConsoleViewer(int renderEveryNHours = 24, int mapRadius = 0, std::ostream& out = std::cout);

        void render(const Grid& grid, const Colony& colony, int currentHour) override;

        bool isOpen() const override { 
            return open_; 
        }

    private:
        void printInitialSummary(const Grid& grid);
        void printReport(const Grid& grid, const Colony& colony, int currentHour);
        void printMap(const Grid& grid, const Colony& colony);

        int renderEveryNHours_;
        int mapRadius_;
        std::ostream& out_;

        bool open_ = true;
        bool initialSummaryPrinted_ = false;
        std::optional<int> lastRenderedHour_;
};

#ifdef USE_SFML
#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include <vector>

class SfmlViewer : public IViewer {
    public:
        SfmlViewer(int gridWidth, int gridHeight, int cellSize = 8);

        void render(const Grid& grid, const Colony& colony, int currentHour) override;

        bool isOpen() const override {
            return window_.isOpen();
        }

        void requestScreenshot(const std::string& path);

    private:
        struct CachedCell {
            CellType type = CellType::EMPTY;
            std::size_t slot = 0;
        };

        void initializeGeometry(int width, int height);
        void updateGeometry(const Grid& grid);
        void appendCell(std::size_t index, CellType type);
        void removeCell(std::size_t index);
        void updateViewSize();
        void resetView();
        void processEvents();
        void updateAnts(const Colony& colony);
        void appendAnt(AntRole role, const Position& pos, float scale, sf::Color halo);

        int cellSize_;
        int gridWidth_ = 0;
        int gridHeight_ = 0;
        bool geometryInitialized_ = false;

        sf::RenderWindow window_;
        std::array<sf::Texture, 4> textures_;
        std::array<sf::VertexArray, 4> geometry_;
        std::array<std::vector<std::size_t>, 4> batchCells_;
        std::array<std::size_t, 4> batchSizes_{};
        std::vector<CachedCell> cachedCells_;
        std::array<sf::Texture, 5> antTextures_;
        std::array<std::vector<sf::Vertex>, 5> antVertices_;
        std::vector<sf::Vertex> haloVertices_;
        sf::View view_;
        float zoom_ = 1.f;
        bool dragging_ = false;
        sf::Vector2i previousMousePosition_;
        std::optional<int> lastTitleHour_;
        std::optional<std::string> pendingScreenshot_;
};

#endif

#endif
