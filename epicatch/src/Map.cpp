#include "../include/Map.hh"

#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace {
char tileSymbol(TileType type) {
	switch (type) {
		case TileType::GRASS: return '.';
		case TileType::BLOCK: return '#';
		case TileType::WATER: return '~';
		case TileType::DEEPWATER: return '+';
		case TileType::POKEMON: return 'P';
		case TileType::CAVERN: return 'C';
		case TileType::END: return 'E';
		default: return '?';
	}
}

void printXAxis(int width) {
	if (width <= 0) return;

	// dizaines (vide pour 0..9, puis 1 pour 10..19, etc.)
	std::cout << "   ";
	for (int x = 0; x < width; ++x) {
		if (x < 10) std::cout << "  ";
		else std::cout << std::setw(2) << (x / 10);
	}
	std::cout << "\n";

	// unités (0..9)
	std::cout << "   ";
	for (int x = 0; x < width; ++x) {
		std::cout << std::setw(2) << (x % 10);
	}
	std::cout << "\n";
}

void printLegend() {
	std::cout << "\nLégende :\n"
	          << "  . : GRASS     # : BLOCK     ~ : WATER     + : DEEPWATER\n"
	          << "  P : POKEMON   C : CAVERN    E : END\n";
}
} // namespace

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
	if (x < 0 || x >= getWidth() || y < 0 || y >= getHeight()) return -1;
	const TileType type = grid[y][x].type;
	return (type == TileType::BLOCK || type == TileType::WATER || type == TileType::DEEPWATER) ? 1 : 0;
}

int Map::getStartX() const { return startX; }
int Map::getStartY() const { return startY; }

void Map::print(bool showLegend) const {
	printXAxis(getWidth());

	for (int y = 0; y < getHeight(); ++y) {
		std::cout << std::setw(2) << y << " ";
		for (int x = 0; x < getWidth(); ++x) {
			std::cout << std::setw(2) << tileSymbol(grid[y][x].type);
		}
		std::cout << "\n";
	}

	if (showLegend) printLegend();
}

void Map::printWithPath(const std::vector<Position> &path, bool showLegend) const {
	std::unordered_set<std::pair<int, int>, std::function<size_t(const std::pair<int, int> &)>> pathSet(
	    0, [](const std::pair<int, int> &p) { return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 1); });

	for (const auto &pos : path) {
		pathSet.insert({pos.x, pos.y});
	}

	printXAxis(getWidth());

	for (int y = 0; y < getHeight(); ++y) {
		std::cout << std::setw(2) << y << " ";
		for (int x = 0; x < getWidth(); ++x) {
			if (pathSet.count({x, y})) {
				std::cout << std::setw(2) << 'X';
				continue;
			}
			std::cout << std::setw(2) << tileSymbol(grid[y][x].type);
		}
		std::cout << "\n";
	}

	if (showLegend) printLegend();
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
