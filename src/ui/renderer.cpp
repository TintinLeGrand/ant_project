#include "renderer.hpp"

#include <array>
#include <iomanip>

#include "../models/ants/ant.hpp"
#include "../models/ants/slaver.hpp"

namespace {

char cellSymbol(const Cell& cell) {
    switch (cell.getType()) {
        case CellType::OBSTACLE:
            return '#';
        case CellType::FOOD:
            return '*';
        case CellType::COLONY:
            return 'N';
        case CellType::EMPTY:
            break;
    }
    return cell.isExplored() ? '.' : ' ';
}

char antSymbol(AntRole role) {
    switch (role) {
        case AntRole::QUEEN:
            return 'Q';
        case AntRole::WORKER:
            return 'o';
        case AntRole::SCOUT:
            return 'e';
        case AntRole::SOLDIER:
            return 's';
        case AntRole::SLAVER:
            return 'X';
    }
    return '?';
}

}

ConsoleViewer::ConsoleViewer(int renderEveryNHours, int mapRadius, std::ostream& out)
    : renderEveryNHours_(renderEveryNHours > 0 ? renderEveryNHours : 1),
      mapRadius_(mapRadius > 0 ? mapRadius : 0),
      out_(out) {}

void ConsoleViewer::render(const Grid& grid, const Colony& colony, int currentHour) {
    if (currentHour % renderEveryNHours_ != 0 || lastRenderedHour_ == currentHour) {
        return;
    }
    lastRenderedHour_ = currentHour;

    if (!initialSummaryPrinted_) {
        printInitialSummary(grid);
        initialSummaryPrinted_ = true;
    }
    printReport(grid, colony, currentHour);
    if (mapRadius_ > 0) {
        printMap(grid, colony);
    }
}

void ConsoleViewer::printInitialSummary(const Grid& grid) {
    std::array<std::size_t, 4> counts{};
    double food = 0.0;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            const auto& cell = grid.getCell(Position(x, y));
            ++counts[static_cast<std::size_t>(cell.getType())];
            food += cell.getFoodAmount();
        }
    }
    out_ << "Grille " << grid.getWidth() << "x" << grid.getHeight()
         << " | Cases initiales : vides=" << counts[static_cast<std::size_t>(CellType::EMPTY)]
         << ", nourriture=" << counts[static_cast<std::size_t>(CellType::FOOD)]
         << ", nid=" << counts[static_cast<std::size_t>(CellType::COLONY)]
         << ", obstacles=" << counts[static_cast<std::size_t>(CellType::OBSTACLE)]
         << " | Nourriture initiale=" << food << std::endl;
}

void ConsoleViewer::printReport(const Grid& grid, const Colony& colony, int currentHour) {
    int explored = 0;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            explored += grid.getCell(Position(x, y)).isExplored();
        }
    }
    const ColonyStats& stats = colony.getStats();
    out_ << "[Jour " << currentHour / colony.getConfig().hoursPerDay << " | Heure " << currentHour << "] "
         << (colony.isQueenAlive() ? "Reine vivante" : "Reine morte")
         << " | Population " << colony.getTotalPopulation()
         << " (ouvrieres " << colony.getWorkerCount(WorkerStage::MINOR)
         << "+" << colony.getWorkerCount(WorkerStage::MAJOR)
         << ", eclaireurs " << colony.getCountByRole(AntRole::SCOUT)
         << ", soldats " << colony.getCountByRole(AntRole::SOLDIER) << ")"
         << " | Nourriture " << std::fixed << std::setprecision(3) << colony.getFoodStock()
         << " (rapportee " << std::setprecision(0) << stats.foodCollected << ")"
         << std::defaultfloat << std::setprecision(6)
         << " | Esclavagistes " << colony.getCountByRole(AntRole::SLAVER)
         << " (tues " << stats.slaversKilled << ", larves volees " << stats.larvaeStolen
         << ", sauvees " << stats.larvaeRescued << ")"
         << " | Explorees " << explored << std::endl;
}

void ConsoleViewer::printMap(const Grid& grid, const Colony& colony) {
    const Position& center = colony.getCenter();
    const int size = 2 * mapRadius_ + 1;
    std::vector<std::string> rows(size, std::string(size, ' '));
    const auto toLocal = [&](const Position& pos, int& row, int& column) {
        column = pos.getX() - center.getX() + mapRadius_;
        row = pos.getY() - center.getY() + mapRadius_;
        return row >= 0 && row < size && column >= 0 && column < size;
    };

    for (int row = 0; row < size; ++row) {
        for (int column = 0; column < size; ++column) {
            const Position pos(center.getX() + column - mapRadius_, center.getY() + row - mapRadius_);
            if (grid.isValidPosition(pos)) {
                rows[row][column] = cellSymbol(grid.getCell(pos));
            }
        }
    }

    int row = 0;
    int column = 0;
    for (const auto& ant : colony.getMembers()) {
        if (ant->isAlive() && toLocal(ant->getPosition(), row, column)) {
            rows[row][column] = antSymbol(ant->getRole());
        }
    }
    for (const auto& slaver : colony.getIntruders()) {
        if (slaver->isAlive() && toLocal(slaver->getPosition(), row, column)) {
            rows[row][column] = antSymbol(AntRole::SLAVER);
        }
    }
    if (colony.isQueenAlive() && toLocal(center, row, column)) {
        rows[row][column] = antSymbol(AntRole::QUEEN);
    }

    const std::string border(size + 2, '-');
    out_ << border << std::endl;
    for (const std::string& line : rows) {
        out_ << '|' << line << '|' << std::endl;
    }
    out_ << border << std::endl;
}

#ifdef USE_SFML

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {

sf::Texture loadQueenTexture() {
    const sf::Image image("assets/ants/QUEEN.png");
    const auto size = image.getSize();
    unsigned int left = size.x;
    unsigned int top = size.y;
    unsigned int right = 0;
    unsigned int bottom = 0;
    // The asset has large transparent margins: size the actual queen, not its canvas.
    for (unsigned int y = 0; y < size.y; ++y) {
        for (unsigned int x = 0; x < size.x; ++x) {
            if (image.getPixel({x, y}).a != 0) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x);
                bottom = std::max(bottom, y);
            }
        }
    }
    if (left == size.x) {
        throw std::runtime_error("L'image de la reine est entierement transparente");
    }
    return sf::Texture(image, false, sf::IntRect(
        {static_cast<int>(left), static_cast<int>(top)},
        {static_cast<int>(right - left + 1), static_cast<int>(bottom - top + 1)}));
}

} // namespace

SfmlViewer::SfmlViewer(int gridWidth, int gridHeight, int cellSize)
    : cellSize_(cellSize),
      textures_{sf::Texture("assets/cells/EMPTY.png"),
                sf::Texture("assets/cells/FOOD.png"),
                sf::Texture("assets/cells/NEST.png"),
                sf::Texture("assets/cells/OBSTACLE.png")},
      queenTexture_(loadQueenTexture()),
      queenSprite_(queenTexture_) {
    if (gridWidth <= 0 || gridHeight <= 0 || cellSize <= 0) {
        throw std::invalid_argument("Les dimensions du rendu doivent etre positives");
    }

    const auto desktop = sf::VideoMode::getDesktopMode().size;
    const sf::Vector2u windowSize{
        std::min(1200u, desktop.x > 80 ? desktop.x - 80 : desktop.x),
        std::min(900u, desktop.y > 100 ? desktop.y - 100 : desktop.y)};
    window_.create(sf::VideoMode(windowSize), "Simulation Colonie de Fourmis");
    window_.setFramerateLimit(60);

    const auto queenSize = queenTexture_.getSize();
    queenSprite_.setOrigin({queenSize.x / 2.f, queenSize.y / 2.f});
    const float queenScale = 1.5f * cellSize_ / std::max(queenSize.x, queenSize.y);
    queenSprite_.setScale({queenScale, queenScale});
    initializeGeometry(gridWidth, gridHeight);
}

void SfmlViewer::initializeGeometry(int width, int height) {
    gridWidth_ = width;
    gridHeight_ = height;
    const auto cellCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    cachedCells_.resize(cellCount);
    batchSizes_.fill(0);
    for (std::size_t batch = 0; batch < geometry_.size(); ++batch) {
        geometry_[batch].setPrimitiveType(sf::PrimitiveType::Triangles);
        // Worst-case capacity allows every cell to change type without frame allocations.
        // Only the active prefix is submitted to the GPU.
        geometry_[batch].resize(cellCount * 6);
        batchCells_[batch].resize(cellCount);
    }
    geometryInitialized_ = false;
    queenSprite_.setPosition({(width / 2 + 0.5f) * cellSize_,
                              (height / 2 + 0.5f) * cellSize_});
    resetView();
}

void SfmlViewer::appendCell(std::size_t index, CellType type) {
    const auto batch = static_cast<std::size_t>(type);
    const auto slot = batchSizes_[batch]++;
    cachedCells_[index] = {type, slot};
    batchCells_[batch][slot] = index;

    const float left = static_cast<float>(index % static_cast<std::size_t>(gridWidth_)) * cellSize_;
    const float top = static_cast<float>(index / static_cast<std::size_t>(gridWidth_)) * cellSize_;
    const float right = left + cellSize_;
    const float bottom = top + cellSize_;
    const auto textureSize = textures_[batch].getSize();
    const float textureWidth = static_cast<float>(textureSize.x);
    const float textureHeight = static_cast<float>(textureSize.y);
    auto* vertices = &geometry_[batch][slot * 6];
    vertices[0] = {{left, top}, sf::Color::White, {0.f, 0.f}};
    vertices[1] = {{right, top}, sf::Color::White, {textureWidth, 0.f}};
    vertices[2] = {{right, bottom}, sf::Color::White, {textureWidth, textureHeight}};
    vertices[3] = vertices[0];
    vertices[4] = vertices[2];
    vertices[5] = {{left, bottom}, sf::Color::White, {0.f, textureHeight}};
}

void SfmlViewer::removeCell(std::size_t index) {
    const auto cached = cachedCells_[index];
    const auto batch = static_cast<std::size_t>(cached.type);
    const auto lastSlot = --batchSizes_[batch];
    if (cached.slot != lastSlot) {
        // Swap-delete a quad; do not rebuild an entire batch for one changed cell.
        const auto movedIndex = batchCells_[batch][lastSlot];
        batchCells_[batch][cached.slot] = movedIndex;
        cachedCells_[movedIndex].slot = cached.slot;
        for (std::size_t vertex = 0; vertex < 6; ++vertex) {
            geometry_[batch][cached.slot * 6 + vertex] = geometry_[batch][lastSlot * 6 + vertex];
        }
    }
}

void SfmlViewer::updateGeometry(const Grid& grid) {
    if (grid.getWidth() != gridWidth_ || grid.getHeight() != gridHeight_) {
        initializeGeometry(grid.getWidth(), grid.getHeight());
    }
    std::size_t index = 0;
    for (int y = 0; y < gridHeight_; ++y) {
        for (int x = 0; x < gridWidth_; ++x, ++index) {
            const auto type = grid.getCell(Position(x, y)).getType();
            if (!geometryInitialized_) {
                appendCell(index, type);
            } else if (cachedCells_[index].type != type) {
                removeCell(index);
                appendCell(index, type);
            }
        }
    }
    geometryInitialized_ = true;
}

void SfmlViewer::updateViewSize() {
    const auto windowSize = window_.getSize();
    if (windowSize.x == 0 || windowSize.y == 0) {
        return;
    }
    const float aspect = static_cast<float>(windowSize.x) / windowSize.y;
    const float mapWidth = static_cast<float>(gridWidth_) * cellSize_;
    const float mapHeight = static_cast<float>(gridHeight_) * cellSize_;
    const float height = std::max(mapHeight, mapWidth / aspect);
    view_.setSize({height * aspect * zoom_, height * zoom_});
}

void SfmlViewer::resetView() {
    zoom_ = 1.f;
    dragging_ = false;
    view_.setCenter({gridWidth_ * (cellSize_ / 2.f), gridHeight_ * (cellSize_ / 2.f)});
    updateViewSize();
}

void SfmlViewer::processEvents() {
    while (const auto event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
            return;
        }
        if (event->is<sf::Event::Resized>()) {
            updateViewSize();
            dragging_ = false;
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Home) {
                resetView();
            }
        } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                const auto before = window_.mapPixelToCoords(wheel->position, view_);
                zoom_ = std::clamp(zoom_ * std::pow(1.2f, -wheel->delta), 0.02f, 4.f);
                updateViewSize();
                view_.move(before - window_.mapPixelToCoords(wheel->position, view_));
            }
        } else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (pressed->button == sf::Mouse::Button::Left) {
                dragging_ = true;
                previousMousePosition_ = pressed->position;
            }
        } else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (released->button == sf::Mouse::Button::Left) {
                dragging_ = false;
            }
        } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            if (dragging_) {
                view_.move(window_.mapPixelToCoords(previousMousePosition_, view_)
                           - window_.mapPixelToCoords(moved->position, view_));
                previousMousePosition_ = moved->position;
            }
        } else if (event->is<sf::Event::FocusLost>() || event->is<sf::Event::MouseLeft>()) {
            dragging_ = false;
        }
    }
}

void SfmlViewer::render(const Grid& grid, const Colony&, int currentHour) {
    processEvents();
    if (!window_.isOpen()) {
        return;
    }

    updateGeometry(grid);
    if (lastTitleHour_ != currentHour) {
        window_.setTitle("Simulation Colonie de Fourmis - Heure " + std::to_string(currentHour));
        lastTitleHour_ = currentHour;
    }
    window_.clear(sf::Color(35, 35, 35));
    window_.setView(view_);
    for (std::size_t batch = 0; batch < geometry_.size(); ++batch) {
        if (batchSizes_[batch] != 0) {
            sf::RenderStates states;
            states.texture = &textures_[batch];
            window_.draw(&geometry_[batch][0], batchSizes_[batch] * 6,
                         sf::PrimitiveType::Triangles, states);
        }
    }
    window_.draw(queenSprite_);
    window_.display();
}

#endif
