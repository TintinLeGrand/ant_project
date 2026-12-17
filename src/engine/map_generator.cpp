#include "map_generator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

int cellCount(const SimulationConfig& config) {
    if (config.gridWidth <= 0 || config.gridHeight <= 0 ||
        config.gridWidth % 2 == 0 || config.gridHeight % 2 == 0) {
        throw std::invalid_argument("Les dimensions du terrain doivent etre positives et impaires");
    }
    const auto area = static_cast<long long>(config.gridWidth) * config.gridHeight;
    if (area > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Terrain trop grand");
    }
    return static_cast<int>(area);
}

void validateConfig(const SimulationConfig& config) {
    const int area = cellCount(config);
    const auto fraction = [](double value) {
        return std::isfinite(value) && value >= 0.0 && value <= 1.0;
    };
    const auto positive = [](double value) {
        return std::isfinite(value) && value > 0.0;
    };
    if (!fraction(config.obstacleCoverage) || !fraction(config.smallFoodCoverage) ||
        !positive(config.smallFoodUnits) || !positive(config.largeFoodStockUnits) ||
        config.largeFoodStockCount < 0 || config.largeFoodStockCells <= 0 ||
        (config.largeFoodStockCount > 0 && config.largeFoodStockCells > area) || config.foodBorderDistance < 0 ||
        config.initialColonyFood < 0) {
        throw std::invalid_argument("Parametres de generation invalides");
    }
    double sum = 0.0;
    for (double weight : config.obstacleBlockFractions) {
        if (!fraction(weight)) {
            throw std::invalid_argument("Repartition des obstacles invalide");
        }
        sum += weight;
    }
    if (std::abs(sum - 1.0) > 1e-9) {
        throw std::invalid_argument("La repartition des blocs doit totaliser 100 %");
    }
    const auto occupied = std::llround(area * config.obstacleCoverage) +
        std::llround(area * config.smallFoodCoverage) +
        static_cast<long long>(config.largeFoodStockCount) * config.largeFoodStockCells + 1;
    if (occupied > area) {
        throw std::invalid_argument("Les stocks, obstacles et la colonie depassent la surface disponible");
    }
}

// Arrondi contraint : couverture exacte en cases, proportions approchées en blocs.
// Le reliquat est petit (au plus 42 cases), indépendant de la taille du terrain.
std::array<int, 6> obstacleCounts(int target, const std::array<double, 6>& fractions) {
    double meanSize = 0.0;
    for (int i = 0; i < 6; ++i) {
        meanSize += (i + 1) * fractions[i];
    }
    const double blocks = target / meanSize;
    std::array<int, 6> base{};
    int remaining = target;
    for (int i = 0; i < 6; ++i) {
        base[i] = std::max(0, static_cast<int>(std::floor(blocks * fractions[i])) - 1);
        remaining -= base[i] * (i + 1);
    }
    const double infinity = std::numeric_limits<double>::infinity();
    std::vector<double> previous(remaining + 1, infinity), next(remaining + 1, infinity);
    std::array<std::vector<int>, 6> choices;
    previous[0] = 0.0;
    for (int i = 0; i < 6; ++i) {
        choices[i].assign(remaining + 1, -1);
        std::fill(next.begin(), next.end(), infinity);
        for (int used = 0; used <= remaining; ++used) {
            if (!std::isfinite(previous[used])) {
                continue;
            }
            const int limit = fractions[i] == 0.0 ? 0 : (remaining - used) / (i + 1);
            for (int count = 0; count <= limit; ++count) {
                const int total = used + count * (i + 1);
                const double error = base[i] + count - blocks * fractions[i];
                const double cost = previous[used] + error * error;
                if (cost < next[total]) {
                    next[total] = cost;
                    choices[i][total] = count;
                }
            }
        }
        previous.swap(next);
    }
    if (!std::isfinite(previous[remaining])) {
        throw std::invalid_argument("Quota de cases incompatible avec les tailles de blocs autorisees");
    }
    for (int i = 5; i >= 0; --i) {
        const int count = choices[i][remaining];
        base[i] += count;
        remaining -= count * (i + 1);
    }
    return base;
}

bool touches(const Grid& grid, const Position& position, CellType type) {
    for (const Position& neighbor : grid.getNeighbors(position)) {
        if (grid.getCell(neighbor).getType() == type) {
            return true;
        }
    }
    return false;
}

std::array<std::vector<Position>, 4> compactShapes(int size) {
    const int width = static_cast<int>(std::ceil(std::sqrt(size)));
    const int height = (size + width - 1) / width;
    std::array<std::vector<Position>, 4> shapes;
    for (auto& shape : shapes) {
        shape.reserve(size);
    }
    for (int i = 0; i < size; ++i) {
        const int x = i % width;
        const int y = i / width;
        shapes[0].emplace_back(x, y);
        shapes[1].emplace_back(height - 1 - y, x);
        shapes[2].emplace_back(width - 1 - x, height - 1 - y);
        shapes[3].emplace_back(y, width - 1 - x);
    }
    return shapes;
}

bool canPlaceFood(const Grid& grid, const Position& origin,
                  const std::vector<Position>& shape, int borderDistance) {
    bool nearBorder = false;
    for (const Position& offset : shape) {
        const Position position(origin.getX() + offset.getX(), origin.getY() + offset.getY());
        if (!grid.isValidPosition(position) || grid.getCell(position).getType() != CellType::EMPTY ||
            touches(grid, position, CellType::FOOD)) {
            return false;
        }
        const int distance = std::min({position.getX(), position.getY(),
            grid.getWidth() - 1 - position.getX(), grid.getHeight() - 1 - position.getY()});
        nearBorder = nearBorder || distance <= borderDistance;
    }
    return nearBorder;
}

void placeFood(Grid& grid, const SimulationConfig& config, std::vector<Position>& candidates,
               std::mt19937& rng) {
    const auto shapes = config.largeFoodStockCount > 0 ? compactShapes(config.largeFoodStockCells)
                                                     : std::array<std::vector<Position>, 4>{};
    std::uniform_int_distribution<int> rotation(0, 3);
    int placed = 0;
    for (const Position& origin : candidates) {
        if (placed == config.largeFoodStockCount) {
            break;
        }
        const int first = rotation(rng);
        for (int turn = 0; turn < 4; ++turn) {
            const auto& shape = shapes[(first + turn) % 4];
            if (!canPlaceFood(grid, origin, shape, config.foodBorderDistance)) {
                continue;
            }
            for (const Position& offset : shape) {
                Cell food(CellType::FOOD);
                food.addFoodAmount(config.largeFoodStockUnits / config.largeFoodStockCells);
                grid.setCell(Position(origin.getX() + offset.getX(), origin.getY() + offset.getY()), food);
            }
            ++placed;
            break;
        }
    }
    if (placed != config.largeFoodStockCount) {
        throw std::runtime_error("Impossible de placer les stocks compacts pres des bordures");
    }

    std::shuffle(candidates.begin(), candidates.end(), rng);
    int remaining = static_cast<int>(std::llround(candidates.size() * config.smallFoodCoverage));
    for (const Position& position : candidates) {
        if (remaining == 0) {
            break;
        }
        if (grid.getCell(position).getType() == CellType::EMPTY && !touches(grid, position, CellType::FOOD)) {
            Cell food(CellType::FOOD);
            food.addFoodAmount(config.smallFoodUnits);
            grid.setCell(position, food);
            --remaining;
        }
    }
    if (remaining != 0) {
        throw std::runtime_error("Pas assez d'espace pour isoler les petits stocks de nourriture");
    }
}

void placeObstacles(Grid& grid, const std::array<int, 6>& counts,
                    std::vector<Position>& candidates, std::mt19937& rng) {
    std::vector<Position> block, frontier;
    block.reserve(6);
    frontier.reserve(24);
    const auto available = [&grid](const Position& position) {
        return grid.getCell(position).getType() == CellType::EMPTY &&
            !touches(grid, position, CellType::OBSTACLE);
    };
    // Les grands blocs sont placés d'abord, avant que les petites cases ne fragmentent l'espace.
    for (int size = 6; size >= 1; --size) {
        int remaining = counts[size - 1];
        if (remaining == 0) {
            continue;
        }
        std::shuffle(candidates.begin(), candidates.end(), rng);
        for (const Position& origin : candidates) {
            if (remaining == 0) {
                break;
            }
            if (!available(origin)) {
                continue;
            }
            block.clear();
            frontier.clear();
            block.push_back(origin);
            while (static_cast<int>(block.size()) < size) {
                for (const Position& neighbor : grid.getNeighbors(block.back())) {
                    if (available(neighbor) &&
                        std::find(block.begin(), block.end(), neighbor) == block.end() &&
                        std::find(frontier.begin(), frontier.end(), neighbor) == frontier.end()) {
                        frontier.push_back(neighbor);
                    }
                }
                if (frontier.empty()) {
                    break;
                }
                std::uniform_int_distribution<std::size_t> choice(0, frontier.size() - 1);
                const std::size_t index = choice(rng);
                block.push_back(frontier[index]);
                frontier[index] = frontier.back();
                frontier.pop_back();
            }
            if (static_cast<int>(block.size()) != size) {
                continue;
            }
            for (const Position& position : block) {
                grid.setCell(position, Cell(CellType::OBSTACLE));
            }
            --remaining;
        }
        if (remaining != 0) {
            throw std::runtime_error("Espace insuffisant pour separer les blocs d'obstacles; reduire la densite");
        }
    }
}

}

Grid generateMap(const SimulationConfig& config, std::mt19937& rng) {
    validateConfig(config);
    const int area = cellCount(config);
    const auto counts = obstacleCounts(static_cast<int>(std::llround(area * config.obstacleCoverage)),
                                      config.obstacleBlockFractions);
    Grid grid(config.gridWidth, config.gridHeight, config);
    Cell nest(CellType::COLONY);
    nest.addFoodAmount(config.initialColonyFood);
    nest.setExplore();
    grid.setCell(Position(config.gridWidth / 2, config.gridHeight / 2), nest);

    std::vector<Position> candidates;
    candidates.reserve(area);
    for (int y = 0; y < config.gridHeight; ++y) {
        for (int x = 0; x < config.gridWidth; ++x) {
            candidates.emplace_back(x, y);
        }
    }
    std::shuffle(candidates.begin(), candidates.end(), rng);
    placeFood(grid, config, candidates, rng);
    placeObstacles(grid, counts, candidates, rng);
    return grid;
}
