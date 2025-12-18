#include "../include/Map.hh"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <string_view>

namespace {
constexpr std::string_view kEmojiGrass = "·";
constexpr std::string_view kEmojiBlock = "🧱";
constexpr std::string_view kEmojiWater = "🌊";
constexpr std::string_view kEmojiDeepWater = "🌀";
constexpr std::string_view kEmojiCavern = "🕳";
constexpr std::string_view kEmojiEnd = "🏁";
constexpr std::string_view kEmojiPokemonFallback = "🐾";
constexpr std::string_view kEmojiPlayer = "🙂";
constexpr std::string_view kEmojiPath = "👣";
constexpr std::string_view kEmojiUnknown = "❓";

constexpr std::string_view kPokemonEmojis[] = {
    "🐛", "🦋", "🐍", "🐢", "🐸", "🦇", "🦂", "🐙", "🦀", "🐠",
    "🦈", "🦅", "🐺", "🦊", "🐰", "🐱", "🐶", "🐵", "🦁", "🐯",
    "🦓", "🐴", "🐮", "🐷", "🐭", "🐹", "🦄", "🦉", "🦖", "🦕",
};

constexpr size_t kPokemonEmojiCount = sizeof(kPokemonEmojis) / sizeof(kPokemonEmojis[0]);

std::string_view tileEmoji(const Tile& tile) {
	switch (tile.type) {
		case TileType::GRASS: return kEmojiGrass;
		case TileType::BLOCK: return kEmojiBlock;
		case TileType::WATER: return kEmojiWater;
		case TileType::DEEPWATER: return kEmojiDeepWater;
		case TileType::POKEMON: return !tile.content.empty() ? std::string_view(tile.content) : kEmojiPokemonFallback;
		case TileType::CAVERN: return kEmojiCavern;
		case TileType::END: return kEmojiEnd;
		default: return kEmojiUnknown;
	}
}

void printXAxis(int width) {
	if (width <= 0) return;

	// dizaines (vide pour 0..9, puis 1 pour 10..19, etc.)
	std::cout << "   ";
	for (int x = 0; x < width; ++x) {
		if (x < 10) std::cout << "   ";
		else std::cout << " " << (x / 10) << " ";
	}
	std::cout << "\n";

	// unités (0..9)
	std::cout << "   ";
	for (int x = 0; x < width; ++x) {
		std::cout << " " << (x % 10) << " ";
	}
	std::cout << "\n";
}

void printLegend() {
	std::cout << "\nLégende :\n"
	          << "  " << kEmojiGrass << " : HERBE   " << kEmojiBlock << " : MUR   " << kEmojiWater << " : EAU   "
	          << kEmojiDeepWater << " : PROFOND\n"
	          << "  " << kEmojiCavern << " : CAVERNE   " << kEmojiEnd << " : SORTIE   " << kEmojiPlayer
	          << " : JOUEUR   " << kEmojiPath << " : CHEMIN\n"
	          << "  🐾 : POKÉMON (un emoji différent par case)\n";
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

	std::vector<Position> pokemonPositions;
	for (int y = 0; y < getHeight(); ++y) {
		for (int x = 0; x < getWidth(); ++x) {
			if (grid[y][x].type == TileType::POKEMON) {
				pokemonPositions.push_back(Position{x, y});
			}
		}
	}

	std::sort(pokemonPositions.begin(), pokemonPositions.end());
	for (size_t i = 0; i < pokemonPositions.size(); ++i) {
		const Position& pos = pokemonPositions[i];
		grid[pos.y][pos.x].content = std::string(kPokemonEmojis[i % kPokemonEmojiCount]);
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
			const Tile& tile = grid[y][x];
			std::cout << tileEmoji(tile);
			std::cout << ((tile.type == TileType::GRASS) ? "  " : " ");
		}
		std::cout << "\n";
	}

	if (showLegend) printLegend();
}

void Map::printWithPath(const std::vector<Position> &path, bool showLegend, const Position *playerPos) const {
	std::unordered_set<Position> pathSet;
	pathSet.reserve(path.size());
	for (const auto& pos : path) pathSet.insert(pos);

	printXAxis(getWidth());

	for (int y = 0; y < getHeight(); ++y) {
		std::cout << std::setw(2) << y << " ";
		for (int x = 0; x < getWidth(); ++x) {
			if (playerPos && playerPos->x == x && playerPos->y == y) {
				std::cout << kEmojiPlayer << " ";
				continue;
			}
			if (pathSet.count(Position{x, y})) {
				std::cout << kEmojiPath << " ";
				continue;
			}
			const Tile& tile = grid[y][x];
			std::cout << tileEmoji(tile);
			std::cout << ((tile.type == TileType::GRASS) ? "  " : " ");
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
	if (type != TileType::POKEMON) grid[y][x].content.clear();
}
