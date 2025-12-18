#include "../include/Map.hh"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <unordered_set>
#include <functional>
#include <stdexcept>

Map::Map(const std::string &filepath) {
    std::ifstream file(filepath);
    if (!file) throw std::runtime_error("Fichier de carte introuvable");

    std::string line;
    std::getline(file, line);
    std::stringstream ss(line);
    ss >> size >> maxMoves;

    grid.resize(size, std::vector<Tile>(size));
    bool spawnSet = false;

    for (int y = 0; y < size; ++y) {
        std::getline(file, line);
        std::stringstream ls(line);
        for (int x = 0; x < size; ++x) {
            std::string typeStr;
            std::getline(ls, typeStr, ',');

            Tile &tile = grid[y][x];
            tile.x = x;
            tile.y = y;
            if (typeStr == "GRASS") tile.type = TileType::GRASS;
            else if (typeStr == "WATER") tile.type = TileType::WATER;
            else if (typeStr == "DEEPWATER") tile.type = TileType::DEEPWATER;
            else if (typeStr == "BLOCK") tile.type = TileType::BLOCK;
            else if (typeStr == "POKEMON") tile.type = TileType::POKEMON;
            else if (typeStr == "CAVERN") tile.type = TileType::CAVERN;
            else if (typeStr == "END") tile.type = TileType::END;
            else tile.type = TileType::GRASS;

            if (!spawnSet && tile.type == TileType::GRASS) {
                startX = x;
                startY = y;
                spawnSet = true;
            }
        }
    }
}

const Tile &Map::getTile(int x, int y) const { return grid[y][x]; }
int Map::getSize() const { return size; }
int Map::getMaxMoves() const { return maxMoves; }
int Map::getWidth() const { return size; }
int Map::getHeight() const { return size; }

int Map::getCell(int x, int y) const {
    if (x < 0 || x >= getWidth() || y < 0 || y >= getHeight())
        return -1;
    TileType type = grid[y][x].type;
    return (type == TileType::BLOCK || type == TileType::WATER || type == TileType::DEEPWATER) ? 1 : 0;
}

int Map::getStartX() const { return startX; }
int Map::getStartY() const { return startY; }

void Map::print() const {

    for (int y = 0; y < getHeight(); ++y) {
        std::cout << std::setw(2) << y << " ";
        for (int x = 0; x < getWidth(); ++x) {
            char symbol;
            switch (grid[y][x].type) {
                case TileType::GRASS:     symbol = '.'; break;
                case TileType::BLOCK:     symbol = '#'; break;
                case TileType::WATER:     symbol = '~'; break;
                case TileType::DEEPWATER: symbol = '+'; break;
                case TileType::POKEMON:   symbol = 'P'; break;
                case TileType::CAVERN:    symbol = 'C'; break;
                case TileType::END:       symbol = 'E'; break;
                default:                  symbol = '?'; break;
            }
            std::cout << std::setw(2) << symbol;
        }
        std::cout << "\n";
    }

    std::cout << "\nLégende :\n"
              << "  . : GRASS     # : BLOCK     ~ : WATER     + : DEEPWATER\n"
              << "  P : POKEMON   C : CAVERN    E : END\n";
}


void Map::printWithPath(const std::vector<Position> &path) const {
    std::unordered_set<std::pair<int, int>, std::function<size_t(const std::pair<int, int> &)>> pathSet(
        0, [](const std::pair<int, int> &p) {
            return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 1);
        });

    for (const auto &pos : path)
        pathSet.insert({pos.x, pos.y});

    for (int y = 0; y < getHeight(); ++y) {
        std::cout << std::setw(2) << y << " ";
        for (int x = 0; x < getWidth(); ++x) {
            if (pathSet.count({x, y})) {
                std::cout << std::setw(2) << 'X';
                continue;
            }

            char symbol;
            switch (grid[y][x].type) {
                case TileType::GRASS:     symbol = '.'; break;
                case TileType::BLOCK:     symbol = '#'; break;
                case TileType::WATER:     symbol = '~'; break;
                case TileType::DEEPWATER: symbol = '+'; break;
                case TileType::POKEMON:   symbol = 'P'; break;
                case TileType::CAVERN:    symbol = 'C'; break;
                case TileType::END:       symbol = 'E'; break;
                default:                  symbol = '?'; break;
            }
            std::cout << std::setw(2) << symbol;
        }
        std::cout << "\n";
    }

    std::cout << "\nLégende :\n"
          << "  . : GRASS     # : BLOCK     ~ : WATER     + : DEEPWATER\n"
          << "  P : POKEMON   C : CAVERN    E : END\n";
}

std::vector<std::pair<int, int>> Map::getAllPokemonPositions() const {
    std::vector<std::pair<int, int>> positions;
    for (int y = 0; y < getHeight(); ++y) {
        for (int x = 0; x < getWidth(); ++x) {
            if (grid[y][x].type == TileType::POKEMON) {
                positions.emplace_back(x, y);
            }
        }
    }
    return positions;
}



TileType Map::getTileType(int x, int y) const {
    if (x < 0 || x >= getWidth() || y < 0 || y >= getHeight()) {
        throw std::out_of_range("Map::getTileType : coordonnées hors limites");
    }
    return grid[y][x].type;
}

void Map::setTileType(int x, int y, TileType type) {
    if (x < 0 || x >= getWidth() || y < 0 || y >= getHeight()) {
        throw std::out_of_range("Map::setTileType : coordonnées hors limites");
    }
    grid[y][x].type = type;
}